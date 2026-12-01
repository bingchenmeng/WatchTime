// ============================================================
// 高性能 HTTP Web 服务器（单文件实现）
//
// 架构说明：
// 1. 主线程（EventLoop）：基于 epoll 实现 Reactor 模式，只负责监听
//    fd 上的 IO 事件（可读/可写），不做耗时的业务逻辑处理。
// 2. 工作线程（ThreadPool）：负责实际耗时的业务逻辑，比如 HTTP 请求
//    解析、访问 MySQL 数据库等，处理完成后通过 eventfd 唤醒主线程
//    把结果发回给客户端。
// 3. HTTP 解析：使用有限状态机（FSM）逐字节/逐行解析请求行、请求头、
//    请求体，比简单的 istringstream 提取更贴近真实服务器的实现方式。
// 4. 数据库：实现一个简单的 MySQL 连接池，避免每次请求都重新建立
//    数据库连接，配合登录/注册接口做增删查改演示。
// 5. 定时器：使用升序链表按超时时间排序，只需检查链表头部即可判断
//    是否有连接超时，避免每次遍历所有连接（O(n) -> 接近 O(1)）。
// 6. 日志：支持同步/异步两种模式，异步模式下业务线程只把日志字符串
//    丢进阻塞队列，由专门的后台线程负责写文件，不阻塞业务处理。
// ============================================================

#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <csignal>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <netinet/in.h>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/sendfile.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <vector>

// MySQL 连接池依赖的头文件。
// Ubuntu/Debian: sudo apt install libmysqlclient-dev
// 编译时需要链接: -lmysqlclient，头文件路径一般在 /usr/include/mysql
#include <mysql/mysql.h>

// ============================================================
// 全局信号标识
// ============================================================
// volatile: 告知编译器不要对这个变量做优化（因为它可能在信号处理函数中被修改）
// sig_atomic_t: 保证在当前平台上对这个类型的读写是原子操作，不会被信号中断打断
// 这是在信号处理函数里唯一安全修改共享变量的方式
volatile sig_atomic_t g_stop = 0;

void handleSignal(int sig)
{
    if (sig == SIGINT || sig == SIGTERM)
        g_stop = 1;
}

// ============================================================
// 阻塞队列 BlockQueue
// ============================================================
// 用于实现异步日志的“生产者-消费者”模型：
// - 生产者（业务线程）：调用 push() 把日志字符串丢进队列，立即返回，不阻塞
// - 消费者（后台写日志线程）：调用 pop() 从队列取出并写入文件
// 互斥锁 mtx_ 保护共享队列，条件变量 cv_ 避免消费者忙等（忙等会浪费 CPU）
template <typename T>
class BlockQueue
{
public:
    explicit BlockQueue(size_t maxSize = 1000) : maxSize_(maxSize), stop_(false) {}

    // 关闭队列：唤醒所有等待中的消费者，让它们检测到 stop_ 并退出
    void close()
    {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            stop_ = true;
        }
        cv_.notify_all();
    }

    // 生产者推入一条日志，队列满了就丢弃最旧的（避免无限内存增长）
    void push(const T& item)
    {
        std::lock_guard<std::mutex> lock(mtx_);
        if (queue_.size() >= maxSize_)
            queue_.pop();
        queue_.push(item);
        cv_.notify_one();
    }

    // 消费者取一条日志，队列为空时阻塞等待，返回 false 表示队列已关闭且无数据
    bool pop(T& item)
    {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_.wait(lock, [this]() { return stop_ || !queue_.empty(); });
        if (queue_.empty()) return false;
        item = std::move(queue_.front());
        queue_.pop();
        return true;
    }

private:
    std::queue<T> queue_;
    size_t maxSize_;
    bool stop_;
    std::mutex mtx_;
    std::condition_variable cv_;
};

// ============================================================
// Logger（支持同步 / 异步两种模式）
// ============================================================
// 同步模式：调用 log() 的线程直接写文件，简单但会阻塞业务线程（磁盘IO慢）
// 异步模式：调用 log() 的线程只把日志字符串塞进阻塞队列，立即返回；
//          由专门的后台线程 writeThread_ 不断从队列取出并写文件。
// 这里用单例模式，全局只有一个 Logger 实例，方便任何地方直接调用。
enum class LogLevel { DEBUG = 0, INFO, WARN, ERROR };

class Logger
{
public:
    static Logger& instance()
    {
        static Logger logger;
        return logger;
    }

    void setLevel(LogLevel level) { level_ = level; }

    void setOutputFile(const std::string& file)
    {
        std::lock_guard<std::mutex> lock(mtx_);
        if (ofs_.is_open()) ofs_.close();
        ofs_.open(file, std::ios::app);
    }

    // 开启异步模式：创建阻塞队列 + 启动后台写线程
    // 必须在程序开始阶段调用一次，且只调用一次
    void enableAsync(size_t queueSize = 2000)
    {
        async_ = true;
        queue_ = std::make_unique<BlockQueue<std::string>>(queueSize);
        writeThread_ = std::thread([this]() { asyncWriteLoop(); });
    }

    // 程序退出前调用，确保队列中剩余日志都落盘
    void stop()
    {
        if (async_ && queue_)
        {
            queue_->close();
            if (writeThread_.joinable()) writeThread_.join();
        }
    }

    void log(LogLevel level, const std::string& msg)
    {
        if (level < level_) return;
        std::string line = formatLine(level, msg);

        if (async_ && queue_)
        {
            // 异步模式：只入队，不写文件，避免阻塞调用者
            queue_->push(line);
        }
        else
        {
            // 同步模式：直接写文件/终端
            writeLine(line);
        }
    }

private:
    Logger() : level_(LogLevel::INFO), async_(false) {}

    // 析构时确保后台线程正常退出，避免程序退出时线程还在跑导致崩溃
    ~Logger() { stop(); }

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    // 后台写线程主循环：不断从队列取日志并写文件，队列关闭且空了才退出
    void asyncWriteLoop()
    {
        std::string line;
        while (queue_->pop(line))
            writeLine(line);
    }

    // 实际写入文件或终端的动作，加锁保护 ofs_（同步模式下可能有多线程并发调用）
    void writeLine(const std::string& line)
    {
        std::lock_guard<std::mutex> lock(mtx_);
        if (ofs_.is_open()) ofs_ << line << std::endl;
        else std::cout << line << std::endl;
    }

    static const char* levelStr(LogLevel l)
    {
        switch (l)
        {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::WARN:  return "WARN ";
        case LogLevel::ERROR: return "ERROR";
        }
        return "?????";
    }

    // 生成 "年-月-日 时:分:秒.毫秒" 格式的时间字符串，方便定位问题发生的时间点
    static std::string nowStr()
    {
        auto now = std::chrono::system_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                      now.time_since_epoch()) % 1000;
        std::time_t t = std::chrono::system_clock::to_time_t(now);
        std::tm tm;
        localtime_r(&t, &tm);
        char buf[64];
        snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d.%03d",
                 tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                 tm.tm_hour, tm.tm_min, tm.tm_sec,
                 static_cast<int>(ms.count()));
        return buf;
    }

    // 拼接出完整一行日志: [时间] [级别] [线程id] 消息内容
    std::string formatLine(LogLevel level, const std::string& msg)
    {
        std::ostringstream oss;
        oss << "[" << nowStr() << "] "
            << "[" << levelStr(level) << "] "
            << "[tid=" << std::this_thread::get_id() << "] "
            << msg;
        return oss.str();
    }

    LogLevel level_;
    bool async_;
    std::mutex mtx_;
    std::ofstream ofs_;

    std::unique_ptr<BlockQueue<std::string>> queue_;
    std::thread writeThread_;
};

// 宏封装：用 ostringstream 支持 << 链式拼接任意类型，最后统一转成字符串写日志
#define LOG_DEBUG(msg) do { std::ostringstream _o; _o << msg; Logger::instance().log(LogLevel::DEBUG, _o.str()); } while(0)
#define LOG_INFO(msg)  do { std::ostringstream _o; _o << msg; Logger::instance().log(LogLevel::INFO,  _o.str()); } while(0)
#define LOG_WARN(msg)  do { std::ostringstream _o; _o << msg; Logger::instance().log(LogLevel::WARN,  _o.str()); } while(0)
#define LOG_ERROR(msg) do { std::ostringstream _o; _o << msg; Logger::instance().log(LogLevel::ERROR, _o.str()); } while(0)

// ============================================================
// 守护进程化
// ============================================================
// 两次 fork 是经典写法：第一次 fork 后父进程退出，子进程调用 setsid()
// 脱离终端控制成为新会话的首进程；第二次 fork 保证子进程不是会话首进程，
// 从而彻底避免它再意外获得控制终端。
int daemonize()
{
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid > 0) exit(0);

    if (setsid() < 0) return -1;

    pid = fork();
    if (pid < 0) return -1;
    if (pid > 0) exit(0);

    umask(0);
    if (chdir("/") < 0) return -1;

    // 把标准输入输出错误都重定向到 /dev/null，避免占用/污染原终端
    int fd = open("/dev/null", O_RDWR);
    if (fd < 0) return -1;
    dup2(fd, STDIN_FILENO);
    dup2(fd, STDOUT_FILENO);
    dup2(fd, STDERR_FILENO);
    if (fd > STDERR_FILENO) close(fd);

    return 0;
}

// ============================================================
// 通用工具函数
// ============================================================

// 用 steady_clock（单调时钟，不受系统时间被人为调整影响）获取毫秒级时间戳，
// 专门用于定时器超时计算，不能用 system_clock（可能被 NTP/人工调时间跳变）
int64_t getNowMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

// 把 fd 设置为非阻塞模式，这是 epoll ET 模式下的必要条件：
// 如果 fd 是阻塞的，一次 read/recv 在没有更多数据时会一直卡住，
// 导致整个事件循环卡死，无法处理其他连接的事件。
int setNonBlocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) { LOG_ERROR("fcntl F_GETFL: " << strerror(errno)); return -1; }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
    {
        LOG_ERROR("fcntl F_SETFL: " << strerror(errno));
        return -1;
    }
    return 0;
}

// 根据文件后缀名返回对应的 Content-Type，让浏览器知道该怎么解析响应体
std::string getContentType(const std::string& path)
{
    if (path.size() >= 5 && path.substr(path.size() - 5) == ".html") return "text/html";
    if (path.size() >= 4 && path.substr(path.size() - 4) == ".css")  return "text/css";
    if (path.size() >= 3 && path.substr(path.size() - 3) == ".js")   return "application/javascript";
    if (path.size() >= 4 && path.substr(path.size() - 4) == ".png")  return "image/png";
    if (path.size() >= 4 && path.substr(path.size() - 4) == ".jpg")  return "image/jpeg";
    if (path.size() >= 5 && path.substr(path.size() - 5) == ".json") return "application/json";
    return "text/plain";
}

// ============================================================
// HTTP 请求有限状态机解析器
// ============================================================
// 真实的 HTTP 服务器不会把整个请求当成一坨字符串用 istringstream 简单
// 提取，而是按状态机逐步推进解析，原因是：
// 1. TCP 是流式协议，一次 recv 未必能读到完整请求，需要保存解析进度，
//    等下次数据到达后接着解析（这里简化为数据收全后一次性解析，但状态
//    机结构和真实场景一致，方便理解和扩展成增量解析）。
// 2. 请求行、请求头、请求体的格式规则不同，分状态处理逻辑更清晰。
//
// 状态迁移：
//   PARSE_LINE（解析请求行）
//        -> PARSE_HEADERS（解析请求头，循环直到遇到空行）
//        -> PARSE_BODY（如果有 Content-Length，按长度读取请求体）
//        -> PARSE_DONE
enum class ParseState { LINE, HEADERS, BODY, COMPLETE, ERROR };

struct HttpRequest
{
    std::string method;   // GET / POST
    std::string path;     // /login、/index.html 等
    std::string version;  // HTTP/1.1
    std::map<std::string, std::string> headers; // 请求头 key-value（key统一转小写）
    std::string body;     // 请求体（POST 数据）
};

// 解析器本身：持有当前解析状态和已解析出的结果，支持增量喂数据
class HttpRequestParser
{
public:
    HttpRequestParser() : state_(ParseState::LINE), contentLength_(0) {}

    // 把新收到的数据追加进内部缓冲区，并尝试推进状态机
    // 命名为 append 是为了贴合 Connection::onRead 里“不断喂数据”的语义，
    // 内部实际逻辑是不断尝试推进状态迁移，直到数据不够或者到达终态为止
    void append(const char* data, size_t len)
    {
        buffer_.append(data, len);
        advance();
    }

    // 保留 parse() 作为字符串版本重载，方便单独测试解析器时直接传 std::string
    bool parse(const std::string& data)
    {
        buffer_ += data;
        advance();
        return state_ == ParseState::COMPLETE;
    }

    // 对外暴露当前状态，Connection 用它判断“是否已经解析出一个完整请求”
    ParseState state() const { return state_; }

    bool hasError() const { return state_ == ParseState::ERROR; }
    const HttpRequest& request() const { return request_; }

    // 解析完一个请求并处理完响应后，如果是 keep-alive 连接需要继续解析
    // 下一个请求，这时要重置状态机（但缓冲区里可能已经有下一个请求的数据，不能清空）
    void reset()
    {
        state_ = ParseState::LINE;
        contentLength_ = 0;
        request_ = HttpRequest();
    }

private:
    // 状态机推进核心：只要当前状态还没到终态（COMPLETE/ERROR），
    // 就不断尝试推进到下一个状态；一旦某一步因为数据不够而返回 false，
    // 就立刻停下来等待下一次 append() 带来更多数据，不会无谓地空转。
    void advance()
    {
        while (state_ != ParseState::COMPLETE && state_ != ParseState::ERROR)
        {
            if (state_ == ParseState::LINE)
            {
                if (!parseRequestLine()) break;
            }
            else if (state_ == ParseState::HEADERS)
            {
                if (!parseHeaders()) break;
            }
            else if (state_ == ParseState::BODY)
            {
                if (!parseBody()) break;
            }
        }
    }

    // 从缓冲区里取出一行（以 \r\n 结尾），取到就从缓冲区里移除这一行并返回 true
    bool getLine(std::string& line)
    {
        size_t pos = buffer_.find("\r\n");
        if (pos == std::string::npos) return false;
        line = buffer_.substr(0, pos);
        buffer_.erase(0, pos + 2); // 连同 \r\n 一起移除
        return true;
    }

    // 解析请求行，例如: "GET /index.html HTTP/1.1"
    // 按空格切成三段：方法、路径、版本号
    bool parseRequestLine()
    {
        std::string line;
        if (!getLine(line)) return false; // 数据还不够一整行，等下次再解析

        size_t sp1 = line.find(' ');
        size_t sp2 = (sp1 == std::string::npos) ? std::string::npos : line.find(' ', sp1 + 1);

        if (sp1 == std::string::npos || sp2 == std::string::npos)
        {
            state_ = ParseState::ERROR;
            return false;
        }

        request_.method = line.substr(0, sp1);
        request_.path = line.substr(sp1 + 1, sp2 - sp1 - 1);
        request_.version = line.substr(sp2 + 1);

        // 目前只支持 GET / POST，其他方法直接判为格式错误，由上层返回 405
        if (request_.method != "GET" && request_.method != "POST")
        {
            state_ = ParseState::ERROR;
            return false;
        }

        state_ = ParseState::HEADERS;
        return true;
    }

    // 循环解析请求头字段，每行格式为 "Key: Value"，直到遇到空行表示头部结束
    // 例如: "Content-Length: 23" / "Host: 127.0.0.1:8080"
    bool parseHeaders()
    {
        while (true)
        {
            std::string line;
            if (!getLine(line)) return false; // 数据不够，等下次

            if (line.empty())
            {
                // 空行代表请求头部分结束，接下来根据 Content-Length 决定是否要读请求体
                auto it = request_.headers.find("content-length");
                if (it != request_.headers.end())
                {
                    contentLength_ = static_cast<size_t>(std::stoul(it->second));
                    state_ = (contentLength_ > 0) ? ParseState::BODY : ParseState::COMPLETE;
                }
                else
                {
                    state_ = ParseState::COMPLETE; // 没有 body，直接解析完成
                }
                return true;
            }

            size_t colon = line.find(':');
            if (colon == std::string::npos)
            {
                state_ = ParseState::ERROR;
                return false;
            }

            std::string key = line.substr(0, colon);
            // value 前面通常有一个空格，例如 "Content-Length: 23" 里的 " 23"，这里跳过它
            size_t valueStart = colon + 1;
            while (valueStart < line.size() && line[valueStart] == ' ') ++valueStart;
            std::string value = line.substr(valueStart);

            // header 的 key 统一转小写存储，避免大小写不一致导致查找失败
            // （HTTP 协议规定 header 名称大小写不敏感）
            for (auto& c : key) c = static_cast<char>(tolower(c));
            request_.headers[key] = value;
        }
    }

    // 根据 Content-Length 判断请求体是否已经收全，收全就进入 DONE 状态
    // 例如 POST /login 请求体: "username=tom&password=123"
    bool parseBody()
    {
        if (buffer_.size() < contentLength_) return false; // 数据还没收全，等下次

        request_.body = buffer_.substr(0, contentLength_);
        buffer_.erase(0, contentLength_);
        state_ = ParseState::COMPLETE;
        return true;
    }

    ParseState state_;
    std::string buffer_;      // 尚未解析的原始数据
    size_t contentLength_;    // 请求体长度（来自 Content-Length 头）
    HttpRequest request_;     // 解析结果
};

// ============================================================
// HttpResponse：封装一次 HTTP 响应
// ============================================================
// 两种响应形态：
// 1. 文本响应（body 字段有内容）：用于注册/登录接口的 JSON 结果、错误页面等，
//    直接把 headers + body 拼起来通过 send() 发送。
// 2. 文件响应（fileFd >= 0）：用于静态资源，只在 headers 里描述文件信息，
//    真正的文件内容通过 sendfile() 走内核零拷贝路径发送，不经过用户态缓冲区，
//    避免大文件读入用户内存造成的额外拷贝开销。
// 用 fileFd 的所有权转移（移动语义）保证同一个 fd 不会被重复关闭。
struct HttpResponse
{
    std::string headers;
    std::string body;
    int fileFd = -1;
    size_t fileSize = 0;

    HttpResponse() = default;

    HttpResponse(HttpResponse&& other) noexcept
        : headers(std::move(other.headers)),
          body(std::move(other.body)),
          fileFd(other.fileFd),
          fileSize(other.fileSize)
    {
        other.fileFd = -1; // 转移所有权后，原对象不再持有 fd，避免析构时重复 close
    }

    HttpResponse& operator=(HttpResponse&& other) noexcept
    {
        if (this != &other)
        {
            if (fileFd >= 0) close(fileFd);
            headers = std::move(other.headers);
            body = std::move(other.body);
            fileFd = other.fileFd;
            fileSize = other.fileSize;
            other.fileFd = -1;
        }
        return *this;
    }

    // 禁止拷贝：fd 只能有一个所有者，拷贝会导致析构时重复关闭同一个 fd
    HttpResponse(const HttpResponse&) = delete;
    HttpResponse& operator=(const HttpResponse&) = delete;

    ~HttpResponse()
    {
        if (fileFd >= 0) close(fileFd);
    }
};

// ============================================================
// MySQL 连接池
// ============================================================
// 每次请求都新建一个数据库连接开销很大（TCP握手 + MySQL 认证），
// 连接池提前建好一批连接放进队列里，用的时候取一个、用完还回去，
// 从而把“建立连接”这个慢操作提前到服务启动阶段做完。
//
// 用互斥锁保护连接队列，用信号量控制“可用连接数”：
// 如果连接都被取完了，取连接的线程会阻塞在信号量上，直到有连接被还回来。
class SqlConnectionPool
{
public:
    static SqlConnectionPool& instance()
    {
        static SqlConnectionPool pool;
        return pool;
    }

    // 初始化连接池：建立 poolSize 个连接放入队列
    // host/user/password/dbName: MySQL 连接信息；port: 默认 3306
    bool init(const std::string& host, const std::string& user,
              const std::string& password, const std::string& dbName,
              unsigned int port, int poolSize)
    {
        for (int i = 0; i < poolSize; ++i)
        {
            MYSQL* conn = mysql_init(nullptr);
            if (!conn)
            {
                LOG_ERROR("mysql_init failed");
                return false;
            }

            if (!mysql_real_connect(conn, host.c_str(), user.c_str(),
                                     password.c_str(), dbName.c_str(),
                                     port, nullptr, 0))
            {
                LOG_ERROR("mysql_real_connect failed: " << mysql_error(conn));
                mysql_close(conn);
                return false;
            }

            connections_.push(conn);
        }

        maxSize_ = poolSize;
        LOG_INFO("mysql connection pool initialized, size=" << poolSize);
        return true;
    }

    // 从池中取一个连接。如果队列空了（连接都被占用），用条件变量阻塞等待，
    // 直到有人调用 release() 归还连接为止。
    MYSQL* getConnection()
    {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_.wait(lock, [this]() { return !connections_.empty(); });
        MYSQL* conn = connections_.front();
        connections_.pop();
        return conn;
    }

    // 用完后归还连接，并唤醒一个可能在等待连接的线程
    void releaseConnection(MYSQL* conn)
    {
        if (!conn) return;
        std::lock_guard<std::mutex> lock(mtx_);
        connections_.push(conn);
        cv_.notify_one();
    }

    ~SqlConnectionPool()
    {
        std::lock_guard<std::mutex> lock(mtx_);
        while (!connections_.empty())
        {
            mysql_close(connections_.front());
            connections_.pop();
        }
    }

private:
    SqlConnectionPool() : maxSize_(0) {}
    SqlConnectionPool(const SqlConnectionPool&) = delete;
    SqlConnectionPool& operator=(const SqlConnectionPool&) = delete;

    std::queue<MYSQL*> connections_;
    int maxSize_;
    std::mutex mtx_;
    std::condition_variable cv_;
};

// ============================================================
// RAII 连接守卫
// ============================================================
// 用 RAII 手法自动管理连接的取出和归还：构造时从池中取一个连接，
// 析构时自动归还，即使中间代码抛异常提前退出作用域，也不会导致
// 连接“借出去了但忘记还”从而永久占用池中资源。
class SqlConnGuard
{
public:
    SqlConnGuard() { conn_ = SqlConnectionPool::instance().getConnection(); }
    ~SqlConnGuard() { SqlConnectionPool::instance().releaseConnection(conn_); }

    MYSQL* get() { return conn_; }

    SqlConnGuard(const SqlConnGuard&) = delete;
    SqlConnGuard& operator=(const SqlConnGuard&) = delete;

private:
    MYSQL* conn_;
};

// ============================================================
// 用户注册 / 登录业务逻辑
// ============================================================
// 表结构（需要提前在 MySQL 中建好）：
//   CREATE TABLE user (
//       username VARCHAR(64) PRIMARY KEY,
//       password VARCHAR(64) NOT NULL
//   );
// 注意：这里密码按需求直接明文存储、明文比较，仅作为演示用途，
// 生产环境必须对密码做加盐哈希（如 bcrypt），不能明文落库。

// 简单地把 SQL 特殊字符做转义，防止最基本的 SQL 注入
// （更严谨的做法是使用参数化查询 mysql_stmt_*，这里为了保持单文件简洁用转义字符串）
std::string sqlEscape(MYSQL* conn, const std::string& input)
{
    std::vector<char> buf(input.size() * 2 + 1);
    unsigned long len = mysql_real_escape_string(conn, buf.data(), input.c_str(), input.size());
    return std::string(buf.data(), len);
}

// 解析 "application/x-www-form-urlencoded" 格式的表单数据
// 例如: "username=tom&password=123" -> {"username": "tom", "password": "123"}
std::map<std::string, std::string> parseFormBody(const std::string& body)
{
    std::map<std::string, std::string> result;
    std::istringstream iss(body);
    std::string pair;

    while (std::getline(iss, pair, '&'))
    {
        size_t eq = pair.find('=');
        if (eq == std::string::npos) continue;
        result[pair.substr(0, eq)] = pair.substr(eq + 1);
    }
    return result;
}

// 返回值：0 = 成功，1 = 用户名已存在，2 = 数据库错误
int registerUser(const std::string& username, const std::string& password)
{
    SqlConnGuard guard;
    MYSQL* conn = guard.get();

    std::string safeUser = sqlEscape(conn, username);
    std::string safePass = sqlEscape(conn, password);

    // 先查是否已存在同名用户，避免主键冲突时才发现（也便于给出明确的错误提示）
    std::string checkSql = "SELECT username FROM user WHERE username='" + safeUser + "'";
    if (mysql_query(conn, checkSql.c_str()) != 0)
    {
        LOG_ERROR("register query failed: " << mysql_error(conn));
        return 2;
    }
    MYSQL_RES* res = mysql_store_result(conn);
    bool exists = res && mysql_num_rows(res) > 0;
    if (res) mysql_free_result(res);
    if (exists) return 1;

    std::string insertSql = "INSERT INTO user(username, password) VALUES('" +
                             safeUser + "', '" + safePass + "')";
    if (mysql_query(conn, insertSql.c_str()) != 0)
    {
        LOG_ERROR("register insert failed: " << mysql_error(conn));
        return 2;
    }
    return 0;
}

// 返回值：0 = 登录成功，1 = 用户名或密码错误，2 = 数据库错误
int loginUser(const std::string& username, const std::string& password)
{
    SqlConnGuard guard;
    MYSQL* conn = guard.get();

    std::string safeUser = sqlEscape(conn, username);
    std::string safePass = sqlEscape(conn, password);

    std::string sql = "SELECT username FROM user WHERE username='" + safeUser +
                       "' AND password='" + safePass + "'";
    if (mysql_query(conn, sql.c_str()) != 0)
    {
        LOG_ERROR("login query failed: " << mysql_error(conn));
        return 2;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    bool matched = res && mysql_num_rows(res) > 0;
    if (res) mysql_free_result(res);

    return matched ? 0 : 1;
}

// (parseFormBody 已在前面定义，这里的重复定义已删除)
    return result;
}

// ============================================================
// HTTP 响应构造辅助函数
// ============================================================

// 拼出标准的响应头部分：状态行 + Content-Type + Content-Length + 连接策略
// keepAlive 为 true 时保留连接以便复用（避免频繁三次握手），否则响应发送完即关闭
std::string buildHeaders(int status, const std::string& contentType,
                          size_t contentLength, bool keepAlive)
{
    std::string statusText;
    if (status == 200) statusText = "OK";
    else if (status == 400) statusText = "Bad Request";
    else if (status == 404) statusText = "Not Found";
    else if (status == 405) statusText = "Method Not Allowed";
    else statusText = "Error";

    std::ostringstream oss;
    oss << "HTTP/1.1 " << status << " " << statusText << "\r\n";
    oss << "Content-Type: " << contentType << "\r\n";
    oss << "Content-Length: " << contentLength << "\r\n";
    oss << "Connection: " << (keepAlive ? "keep-alive" : "close") << "\r\n";
    oss << "\r\n";
    return oss.str();
}

// 构造一个纯文本/JSON 类响应（不涉及文件），headers 和 body 一起发送
HttpResponse makeTextResponse(int status, const std::string& contentType,
                               const std::string& body, bool keepAlive)
{
    HttpResponse resp;
    resp.body = body;
    resp.headers = buildHeaders(status, contentType, body.size(), keepAlive);
    return resp;
}

// ============================================================
// 路由分发：根据请求方法和路径，决定这个请求该怎么处理
// ============================================================
// - POST /register：注册新用户（表单格式 username=xxx&password=xxx）
// - POST /login：登录校验
// - GET  其他路径：当作静态文件请求，从 www 目录下读取对应文件
// keepAlive 由调用方根据请求头 Connection 字段算好传进来
HttpResponse handleRequest(const HttpRequest& req, bool keepAlive)
{
    if (req.method == "POST" && req.path == "/register")
    {
        auto form = parseFormBody(req.body);
        int ret = registerUser(form["username"], form["password"]);
        if (ret == 0)
            return makeTextResponse(200, "application/json", "{\"ok\":true,\"msg\":\"register success\"}", keepAlive);
        if (ret == 1)
            return makeTextResponse(200, "application/json", "{\"ok\":false,\"msg\":\"user exists\"}", keepAlive);
        return makeTextResponse(500, "application/json", "{\"ok\":false,\"msg\":\"db error\"}", keepAlive);
    }

    if (req.method == "POST" && req.path == "/login")
    {
        auto form = parseFormBody(req.body);
        int ret = loginUser(form["username"], form["password"]);
        if (ret == 0)
            return makeTextResponse(200, "application/json", "{\"ok\":true,\"msg\":\"login success\"}", keepAlive);
        if (ret == 1)
            return makeTextResponse(200, "application/json", "{\"ok\":false,\"msg\":\"bad credentials\"}", keepAlive);
        return makeTextResponse(500, "application/json", "{\"ok\":false,\"msg\":\"db error\"}", keepAlive);
    }

    if (req.method != "GET")
        return makeTextResponse(405, "text/html", "<h1>405 Method Not Allowed</h1>", keepAlive);

    // 防止路径穿越攻击（如 ../../etc/passwd）
    if (req.path.find("..") != std::string::npos)
        return makeTextResponse(400, "text/html", "<h1>400 Bad Request</h1>", keepAlive);

    std::string path = req.path;
    if (path == "/" || path.empty())
        path = "/index.html";

    std::string filePath = "www" + path;
    int fd = open(filePath.c_str(), O_RDONLY);
    if (fd < 0)
        return makeTextResponse(404, "text/html", "<h1>404 Not Found</h1>", keepAlive);

    struct stat st;
    if (fstat(fd, &st) < 0 || !S_ISREG(st.st_mode))
    {
        close(fd);
        return makeTextResponse(404, "text/html", "<h1>404 Not Found</h1>", keepAlive);
    }

    // 静态文件走 sendfile 零拷贝发送，这里只准备好 headers 和文件描述符，
    // 真正的发送逻辑在 Connection::onWrite 里完成
    HttpResponse resp;
    resp.fileFd = fd;
    resp.fileSize = static_cast<size_t>(st.st_size);
    resp.headers = buildHeaders(200, getContentType(path), resp.fileSize, keepAlive);
    return resp;
}

// ============================================================
// 升序链表定时器
// ============================================================
// 原来的做法是每次 tick 都遍历所有连接检查是否超时，是 O(n) 的开销。
// 改成升序链表后：每个连接对应一个定时器节点，节点按“超时时间”从小到
// 大排列在链表中，超时时间最早的节点永远在链表头部。这样每次检查超时，
// 只需要从头开始看，遇到第一个“还没到期”的节点就可以停止，不用扫完
// 全部连接。当某个连接有新的数据往来（活跃了），需要把它的定时器从链表
// 中摘下来，按新的超时时间重新插入到正确位置（adjust）。
struct TimerNode
{
    int fd;                 // 对应的连接 fd，用于超时后定位要关闭的连接
    int64_t expireAt;       // 到期时间（ms），用 getNowMs() 的时间基准
    TimerNode* prev = nullptr;
    TimerNode* next = nullptr;
};

// 带头尾哨兵节点的双向链表，按 expireAt 升序排列
// 用哨兵节点（head_/tail_不存数据）可以让插入/删除逻辑不用特判链表空/头/尾这些边界情况
class SortedTimerList
{
public:
    SortedTimerList()
    {
        head_ = new TimerNode{-1, 0};
        tail_ = new TimerNode{-1, 0};
        head_->next = tail_;
        tail_->prev = head_;
    }

    ~SortedTimerList()
    {
        TimerNode* cur = head_;
        while (cur)
        {
            TimerNode* next = cur->next;
            delete cur;
            cur = next;
        }
    }

    // 新增一个定时器节点，并记录 fd -> 节点指针的映射，方便后续 O(1) 定位到该节点
    TimerNode* addTimer(int fd, int64_t expireAt)
    {
        TimerNode* node = new TimerNode{fd, expireAt};
        insertNode(node);
        fdToNode_[fd] = node;
        return node;
    }

    // 连接有新的数据往来时调用：更新超时时间，并把节点摘下来重新插入到正确位置，
    // 保持链表整体的升序特性不被破坏。
    // 返回 false 表示这个 fd 目前没有对应的定时器节点（调用方可据此决定是否要新建一个）。
    bool adjustTimer(int fd, int64_t newExpireAt)
    {
        auto it = fdToNode_.find(fd);
        if (it == fdToNode_.end()) return false;

        TimerNode* node = it->second;
        node->expireAt = newExpireAt;

        detachNode(node);
        insertNode(node);
        return true;
    }

    // 连接关闭时调用：把对应的定时器节点从链表和映射表中彻底移除并释放内存
    void delTimer(int fd)
    {
        auto it = fdToNode_.find(fd);
        if (it == fdToNode_.end()) return;

        TimerNode* node = it->second;
        detachNode(node);
        delete node;
        fdToNode_.erase(it);
    }

    // 从链表头部开始收集所有已经超时的 fd（expireAt <= now），
    // 因为链表是按 expireAt 升序排列的，一旦遇到没超时的节点就可以立即停止，
    // 不需要继续往后扫描，这就是升序链表相比“遍历所有连接”更高效的关键。
    std::vector<int> getExpired(int64_t now)
    {
        std::vector<int> expired;
        TimerNode* cur = head_->next;
        while (cur != tail_ && cur->expireAt <= now)
        {
            expired.push_back(cur->fd);
            cur = cur->next;
        }
        return expired;
    }

private:
    // 从链表中摘下节点（不释放内存），只是断开前后指针的连接
    void detachNode(TimerNode* node)
    {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }

    // 从链表头部（head_ 之后）开始线性查找第一个 expireAt 大于新节点的位置插入，
    // 保证插入后链表依然保持升序。这一步是 O(n)，但比整体遍历所有连接判断超时更聚焦。
    void insertNode(TimerNode* node)
    {
        TimerNode* cur = head_->next;
        while (cur != tail_ && cur->expireAt <= node->expireAt)
            cur = cur->next;

        node->prev = cur->prev;
        node->next = cur;
        cur->prev->next = node;
        cur->prev = node;
    }

    TimerNode* head_;
    TimerNode* tail_;
    std::map<int, TimerNode*> fdToNode_; // fd -> 节点指针，用于 O(1) 定位节点做调整/删除
};

// ============================================================
// ThreadPool
// ============================================================
// 经典的固定大小线程池：预先创建 N 个工作线程，都阻塞等待任务队列里的任务。
// 主线程（EventLoop）只管往队列里丢任务（addTask），不用关心谁来执行，
// 从而避免了“来一个请求就创建一个线程”的高昂开销。
class ThreadPool
{
public:
    explicit ThreadPool(int numThreads) : stop_(false)
    {
        for (int i = 0; i < numThreads; ++i)
        {
            workers_.emplace_back([this]()
            {
                while (true)
                {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(mtx_);
                        cv_.wait(lock, [this]() { return stop_ || !tasks_.empty(); });
                        if (stop_ && tasks_.empty()) return;
                        task = std::move(tasks_.front());
                        tasks_.pop();
                    }
                    if (task)
                    {
                        // 捕获业务逻辑抛出的异常，避免单个任务出错导致整个工作线程崩溃退出
                        try { task(); }
                        catch (const std::exception& e) { LOG_ERROR("task exception: " << e.what()); }
                        catch (...) { LOG_ERROR("task unknown exception"); }
                    }
                }
            });
        }
    }

    ~ThreadPool()
    {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            stop_ = true;
        }
        cv_.notify_all(); // 唤醒所有还在等待任务的线程，让它们检测到 stop_ 后退出
        for (auto& t : workers_)
            if (t.joinable()) t.join();
    }

    void addTask(std::function<void()> task)
    {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            tasks_.push(std::move(task));
        }
        cv_.notify_one(); // 只需唤醒一个线程来处理这一个新任务
    }

private:
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex mtx_;
    std::condition_variable cv_;
    bool stop_;
};

// ============================================================
// Epoll 封装
// ============================================================
// 把 epoll_create1/epoll_ctl/epoll_wait 这几个裸系统调用封装成面向对象接口，
// 上层 EventLoop 只需要调用 add/mod/del/wait，不需要关心 epoll 的具体细节。
class Epoll
{
public:
    Epoll()
    {
        epollfd_ = epoll_create1(0);
        if (epollfd_ < 0) { LOG_ERROR("epoll_create1: " << strerror(errno)); exit(1); }
    }
    ~Epoll() { close(epollfd_); }

    void add(int fd, uint32_t events)
    {
        struct epoll_event ev;
        memset(&ev, 0, sizeof(ev));
        ev.events = events;
        ev.data.fd = fd;
        if (epoll_ctl(epollfd_, EPOLL_CTL_ADD, fd, &ev) < 0)
            LOG_ERROR("epoll ADD fd=" << fd << ": " << strerror(errno));
    }

    void mod(int fd, uint32_t events)
    {
        struct epoll_event ev;
        memset(&ev, 0, sizeof(ev));
        ev.events = events;
        ev.data.fd = fd;
        if (epoll_ctl(epollfd_, EPOLL_CTL_MOD, fd, &ev) < 0)
            LOG_ERROR("epoll MOD fd=" << fd << ": " << strerror(errno));
    }

    void del(int fd)
    {
        if (epoll_ctl(epollfd_, EPOLL_CTL_DEL, fd, nullptr) < 0)
        {
            // EBADF/ENOENT 通常是连接已经关闭导致的正常情况，不算真正的错误，不打日志
            if (errno != EBADF && errno != ENOENT)
                LOG_ERROR("epoll DEL fd=" << fd << ": " << strerror(errno));
        }
    }

    int wait(std::vector<struct epoll_event>& events, int timeoutMs)
    {
        events.resize(1024);
        int n = epoll_wait(epollfd_, events.data(),
                           static_cast<int>(events.size()), timeoutMs);
        if (n > 0) events.resize(n);
        return n;
    }

private:
    int epollfd_;
};

// ============================================================
// 前向声明
// ============================================================
// EventLoop、Connection 会互相引用，Channel 需要用到 EventLoop，
// 所以这里先做前向声明，避免头文件式的循环依赖问题。

class EventLoop;
class Connection;

// ============================================================
// Channel：一个 fd 的事件回调封装
// ============================================================
// Channel 不持有 fd 的所有权（不负责 open/close），只负责：
// 1. 记录这个 fd 当前关心哪些事件（EPOLLIN/EPOLLOUT）
// 2. 事件触发时，调用对应注册好的回调函数（读回调/写回调）
// 这样 EventLoop 只需要跟 Channel 打交道，不需要关心 fd 背后到底是
// 监听 socket、连接 socket 还是 eventfd，实现了统一调度。
class Channel
{
public:
    using Callback = std::function<void()>;

    Channel(EventLoop* loop, int fd) : loop_(loop), fd_(fd) {}
    ~Channel() = default;

    int fd() const { return fd_; }
    uint32_t events() const { return events_; }

    void setReadCallback(Callback cb)  { readCallback_ = std::move(cb); }
    void setWriteCallback(Callback cb) { writeCallback_ = std::move(cb); }

    // 关注读事件，并让 EventLoop 去更新 epoll 里的监听事件
    void enableRead();
    // 关注写事件（通常在有数据要发送、但一次没发完时打开）
    void enableWrite();
    // 取消关注写事件（数据发完了就不需要继续被 EPOLLOUT 唤醒，省 CPU）
    void disableWrite();

    // epoll_wait 返回后，EventLoop 会把该 fd 实际发生的事件传进来，
    // 由 Channel 自己决定调用读回调还是写回调。
    void handleEvent(uint32_t revents)
    {
        // 对端关闭连接、出错、挂起，都统一走读回调（读回调里 recv 会返回 0 或出错，
        // 由业务逻辑统一处理关闭逻辑，避免在多个地方写关闭连接的代码）
        if (revents & (EPOLLRDHUP | EPOLLERR | EPOLLHUP))
        {
            if (readCallback_) readCallback_();
            return;
        }
        if ((revents & EPOLLIN) && readCallback_)
            readCallback_();
        if ((revents & EPOLLOUT) && writeCallback_)
            writeCallback_();
    }

private:
    EventLoop* loop_;
    int fd_;
    uint32_t events_ = 0;
    Callback readCallback_;
    Callback writeCallback_;
};

// ============================================================
// EventLoop：事件循环，整个服务器的调度中枢
// ============================================================
// 职责：
// 1. 循环调用 epoll_wait，把就绪事件分发给对应的 Channel
// 2. 提供 runInLoop：让子线程（线程池）能把回调安全地丢回主线程执行
//    （用 eventfd 唤醒 epoll_wait，避免子线程直接操作 socket 引发线程安全问题）
// 3. 维护升序链表定时器，定期检测并关闭超时连接
class EventLoop
{
public:
    explicit EventLoop(ThreadPool* pool);
    ~EventLoop();

    ThreadPool* getThreadPool() { return pool_; }

    // 启动事件循环，会一直阻塞直到 g_stop 被信号处理函数置位
    void loop();

    // 线程安全：无论调用者是主线程还是子线程，都能正确把 cb 放到主线程执行。
    // 如果当前就在主线程调用，直接执行；否则丢进待执行队列，并唤醒 epoll_wait。
    void runInLoop(std::function<void()> cb);

    // Channel 关注的事件变化后，通过这两个接口同步到 epoll
    void updateChannel(Channel* ch);
    void removeChannel(Channel* ch);

    void addConnection(std::shared_ptr<Connection> conn);
    // 有些 fd 在事件处理过程中就需要标记关闭，但直接 erase 可能导致
    // 正在遍历的容器被破坏，所以先记录下来，等这轮事件处理完再统一清理
    void queueClose(int fd) { pendingClose_.insert(fd); }

    // 定时器相关：每次连接有活动时，刷新它的超时时间
    void refreshTimer(int fd, int64_t timeoutMs);
    void removeTimer(int fd);

private:
    void handleWakeup();
    void doPendingFunctors();
    // 从升序链表头部取出所有已超时的连接并关闭
    void checkTimeouts();

    ThreadPool* pool_;
    Epoll epoll_;

    std::map<int, Channel*> channels_;
    std::map<int, std::shared_ptr<Connection>> connections_;
    std::set<int> pendingClose_;

    SortedTimerList timerList_; // 升序链表定时器，替代逐个遍历判断超时

    bool running_;

    int wakeupFd_;
    Channel* wakeupChannel_;

    std::thread::id loopThreadId_;
    std::mutex mtx_;
    std::vector<std::function<void()>> pendingFunctors_;
};

// ============================================================
// Channel 方法实现（放在 EventLoop 定义之后，因为要用到 EventLoop 的接口）
// ============================================================

void Channel::enableRead()  { events_ |= EPOLLIN;  loop_->updateChannel(this); }
void Channel::enableWrite() { events_ |= EPOLLOUT; loop_->updateChannel(this); }
void Channel::disableWrite(){ events_ &= ~EPOLLOUT; loop_->updateChannel(this); }

// ============================================================
// EventLoop 方法实现
// ============================================================

EventLoop::EventLoop(ThreadPool* pool)
    : pool_(pool),
      running_(true),
      loopThreadId_(std::this_thread::get_id())
{
    // eventfd 是 Linux 提供的一种轻量级 fd，专门用来做线程间事件通知。
    // 子线程往这个 fd 写一个数值，主线程 epoll_wait 就会被唤醒去处理待办任务，
    // 这样就不需要用一个额外的管道（pipe）来做同样的事情。
    wakeupFd_ = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (wakeupFd_ < 0) { LOG_ERROR("eventfd: " << strerror(errno)); exit(1); }

    wakeupChannel_ = new Channel(this, wakeupFd_);
    wakeupChannel_->setReadCallback([this]() { handleWakeup(); });
    wakeupChannel_->enableRead();
}

EventLoop::~EventLoop()
{
    if (wakeupChannel_)
    {
        removeChannel(wakeupChannel_);
        delete wakeupChannel_;
        wakeupChannel_ = nullptr;
    }
    if (wakeupFd_ >= 0) close(wakeupFd_);
}

// 判断当前调用者是否就是事件循环所在的线程：
// 如果是，直接执行 cb（没必要多绕一圈）；
// 如果不是（通常是线程池里的工作线程），说明不能直接操作 socket/Connection，
// 必须把 cb 丢进待执行队列，再通过 eventfd 唤醒主线程，让主线程在安全的时机执行它。
void EventLoop::runInLoop(std::function<void()> cb)
{
    if (std::this_thread::get_id() == loopThreadId_)
    {
        cb();
    }
    else
    {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            pendingFunctors_.push_back(std::move(cb));
        }
        uint64_t one = 1;
        ssize_t n = write(wakeupFd_, &one, sizeof(one));
        (void)n; // 唤醒失败不是致命错误，队列里的任务下一轮 epoll_wait 超时后也会被处理
    }
}

void EventLoop::handleWakeup()
{
    uint64_t one;
    ssize_t n = read(wakeupFd_, &one, sizeof(one));
    (void)n;
    doPendingFunctors();
}

// 把待执行队列 swap 到局部变量再执行，而不是直接在锁内执行，
// 这样可以尽快释放锁，避免子线程往队列里塞任务时被主线程执行任务的耗时阻塞
void EventLoop::doPendingFunctors()
{
    std::vector<std::function<void()>> functors;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        functors.swap(pendingFunctors_);
    }
    for (auto& f : functors)
        if (f) f();
}

// 事件循环主体：只要没收到退出信号，就一直循环
// epoll_wait -> 分发事件 -> 处理跨线程任务 -> 检查超时连接 -> 清理待关闭连接
void EventLoop::loop()
{
    std::vector<struct epoll_event> events;

    while (running_ && !g_stop)
    {
        // 超时时间设为 1000ms，这样即使没有任何 IO 事件，也能每秒醒来检查一次
        // 定时器链表，及时清理超过 30 秒没有活动的连接
        int n = epoll_.wait(events, 1000);
        if (n < 0)
        {
            if (errno == EINTR) continue; // 被信号打断，不是真正的错误
            LOG_ERROR("epoll_wait: " << strerror(errno));
            continue;
        }

        for (int i = 0; i < n; ++i)
        {
            int fd = events[i].data.fd;
            auto it = channels_.find(fd);
            if (it != channels_.end())
                it->second->handleEvent(events[i].events);
        }

        // 处理线程池丢回来的回调（比如 HTTP 处理完了，要把响应写回客户端）
        doPendingFunctors();
        // 检查升序链表头部，关闭所有已经超时的连接
        checkTimeouts();

        // 统一清理本轮标记为待关闭的连接，避免在事件处理过程中直接 erase
        // 导致 map 迭代器失效
        for (int fd : pendingClose_)
        {
            removeTimer(fd);
            connections_.erase(fd);
        }
        pendingClose_.clear();
    }

    LOG_INFO("event loop exit");
}

// Channel 第一次关注事件时，需要把它加入 epoll 监听（EPOLL_CTL_ADD）；
// 之后事件类型变化（比如加上/去掉 EPOLLOUT），只需要 MOD，不需要重新 ADD
void EventLoop::updateChannel(Channel* ch)
{
    int fd = ch->fd();
    if (channels_.find(fd) == channels_.end())
    {
        channels_[fd] = ch;
        epoll_.add(fd, ch->events());
    }
    else
    {
        epoll_.mod(fd, ch->events());
    }
}

void EventLoop::removeChannel(Channel* ch)
{
    int fd = ch->fd();
    channels_.erase(fd);
    epoll_.del(fd);
}

// 刷新某个连接的超时时间：新连接建立、或者这个连接上有任何读写活动时调用。
// 如果链表里已经有这个 fd 对应的节点，就调整它的位置（adjustTimer）；
// 否则说明是第一次注册，直接插入新节点。
void EventLoop::refreshTimer(int fd, int64_t timeoutMs)
{
    int64_t expireAt = getNowMs() + timeoutMs;
    if (!timerList_.adjustTimer(fd, expireAt))
        timerList_.addTimer(fd, expireAt);
}

void EventLoop::removeTimer(int fd)
{
    timerList_.delTimer(fd);
}

// 从升序链表头部取出所有已经超时的 fd，逐个关闭对应连接。
// 注意这里不能直接 erase(connections_[fd])，而是走 queueClose 统一在
// loop() 末尾清理，避免正在处理事件的过程中破坏 map 结构。
void EventLoop::checkTimeouts()
{
    int64_t now = getNowMs();
    std::vector<int> expired = timerList_.getExpired(now);

    for (int fd : expired)
    {
        LOG_INFO("connection timeout: fd=" << fd);
        queueClose(fd);
    }
}

// ============================================================
// Connection：一条 HTTP 连接的完整生命周期管理
// ============================================================
// 职责：
// 1. 非阻塞读取客户端数据，喂给 HttpRequestParser 做状态机解析
// 2. 解析完一个完整请求后，把业务处理（路由、文件IO、数据库操作）
//    丢给线程池执行，避免阻塞主线程的事件循环
// 3. 线程池处理完后，通过 EventLoop::runInLoop 把响应数据丢回主线程发送
// 4. 支持普通文本响应和 sendfile 零拷贝文件响应两种方式
class Connection : public std::enable_shared_from_this<Connection>
{
public:
    // 非活跃连接超时时间：30 秒内没有任何读写活动就会被定时器关闭
    static const int64_t TIMEOUT_MS = 30000;

    Connection(EventLoop* loop, int fd);
    ~Connection();

    int fd() const { return fd_; }
    Channel* channel() { return channel_; }

    void onRead();
    void onWrite();

    // 把处理好的响应设置进来，并打开写事件，等待 epoll 通知可写时发送
    void setResponse(HttpResponse&& resp, bool keepAlive);

private:
    // 状态机解析出一个完整请求后，调用这个方法把请求丢给线程池处理
    void submitRequest();

    EventLoop* loop_;
    int fd_;
    Channel* channel_;

    HttpRequestParser parser_; // 有限状态机解析器，支持跨多次 recv 累积解析

    std::string outBuffer_;

    int fileFd_ = -1;
    size_t fileSize_ = 0;
    size_t fileOffset_ = 0;

    bool closeAfterWrite_ = false; // 是否在这次响应发送完之后关闭连接（非 keep-alive）
    bool processing_ = false;      // 是否有请求正在线程池里处理，避免重复提交
};

// 之所以把这个实现放在 Connection 类完整定义之后，而不是紧跟 EventLoop 的其他方法，
// 是因为这里用到了 conn->fd()，编译器需要看到 Connection 的完整类型定义（而不仅仅是前向声明）
// 才能生成对应的成员函数调用代码。
void EventLoop::addConnection(std::shared_ptr<Connection> conn)
{
    connections_[conn->fd()] = conn;
}

// ============================================================
// Connection 方法实现
// ============================================================

Connection::Connection(EventLoop* loop, int fd)
    : loop_(loop),
      fd_(fd),
      channel_(new Channel(loop, fd))
{
    channel_->setReadCallback([this]() { onRead(); });
    channel_->setWriteCallback([this]() { onWrite(); });
    channel_->enableRead();

    // 新连接建立时立即注册一个定时器，30 秒内没有活动就会被清理
    loop_->refreshTimer(fd_, TIMEOUT_MS);
}

Connection::~Connection()
{
    // 必须先把这个 fd 从定时器链表里摘除，再关闭 fd。
    // 否则 close(fd_) 之后，操作系统可能把这个 fd 数字立刻分配给
    // 新连接，而升序链表里还留着旧的定时器节点，等它超时触发时
    // queueClose 就会误杀一个根本不相关的新连接。
    loop_->removeTimer(fd_);
    loop_->removeChannel(channel_);
    delete channel_;
    if (fileFd_ >= 0) close(fileFd_);
    close(fd_);
    LOG_DEBUG("connection closed: fd=" << fd_);
}

// 非阻塞循环读取，直到 recv 返回 EAGAIN（数据读完了）或者对端关闭连接。
// 每读到一批数据就喂给状态机解析器，解析器内部自己维护跨多次调用的状态，
// 一旦解析器判断“一个完整请求已经收完”，就立刻提交给线程池处理。
void Connection::onRead()
{
    loop_->refreshTimer(fd_, TIMEOUT_MS); // 有读事件，刷新超时时间

    char buf[4096];

    while (true)
    {
        ssize_t n = recv(fd_, buf, sizeof(buf), 0);

        if (n > 0)
        {
            parser_.append(buf, static_cast<size_t>(n));
        }
        else if (n == 0)
        {
            loop_->queueClose(fd_); // 对端正常关闭
            return;
        }
        else
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break; // 数据读完了
            if (errno == EINTR) continue;
            LOG_ERROR("recv fd=" << fd_ << ": " << strerror(errno));
            loop_->queueClose(fd_);
            return;
        }
    }

    // 状态机判断是否已经解析出一个完整请求（请求行+请求头+可能的请求体）
    if (!processing_ && parser_.state() == ParseState::COMPLETE)
    {
        processing_ = true;
        submitRequest();
    }
    else if (parser_.state() == ParseState::ERROR)
    {
        // 请求格式错误，直接返回 400 并关闭连接
        HttpResponse resp = makeTextResponse(400, "text/html", "<h1>400 Bad Request</h1>", false);
        setResponse(std::move(resp), false);
    }
}

// 判断请求头里 Connection 字段是否要求保持连接。
// HTTP/1.1 默认就是 keep-alive，除非显式写 "Connection: close"；
// 简单起见这里只要不是明确 close 就当作 keep-alive。
static bool wantsKeepAlive(const HttpRequest& req)
{
    auto it = req.headers.find("connection");
    if (it == req.headers.end()) return req.version == "HTTP/1.1";
    std::string v = it->second;
    for (auto& c : v) c = static_cast<char>(tolower(c));
    return v.find("close") == std::string::npos;
}

// 状态机解析出一个完整请求后，把请求丢进线程池处理（业务逻辑 + 磁盘IO都在工作线程做），
// 处理完之后再通过 loop_->runInLoop 切回主线程发送响应，避免多个线程同时操作同一个 fd。
void Connection::submitRequest()
{
    HttpRequest req = parser_.request(); // 拷贝出来，避免工作线程和主线程共享 parser_
    bool keepAlive = wantsKeepAlive(req);
    std::weak_ptr<Connection> weakSelf = shared_from_this();
    EventLoop* loop = loop_;

    loop->getThreadPool()->addTask([weakSelf, req, keepAlive, loop]()
    {
        // 用 shared_ptr 包装 HttpResponse：
        // HttpResponse 内部管理着文件描述符，为了避免重复 close 同一个 fd，
        // 它的拷贝构造被禁用（只能移动）。但 std::function 要求捕获的 lambda
        // 必须整体可拷贝构造，直接按值捕获 HttpResponse 会导致编译失败。
        // 包一层 shared_ptr 后，lambda 捕获的是"指针"，指针本身可以自由拷贝，
        // 而指向的 HttpResponse 对象在整个传递过程中始终只有一份实例。
        auto resp = std::make_shared<HttpResponse>(handleRequest(req, keepAlive));

        loop->runInLoop([weakSelf, resp, keepAlive]()
        {
            auto conn = weakSelf.lock();
            if (!conn) return; // 连接已经被关闭，响应直接丢弃
            conn->setResponse(std::move(*resp), keepAlive);
        });
    });
}

// 把处理好的响应挂到发送缓冲区，并打开 EPOLLOUT，等 epoll 通知可写时真正发送。
// 如果是文件响应，headers 先放进 outBuffer_，文件内容用 sendfile 单独处理。
void Connection::setResponse(HttpResponse&& resp, bool keepAlive)
{
    loop_->refreshTimer(fd_, TIMEOUT_MS);

    outBuffer_ = std::move(resp.headers);
    if (resp.fileFd >= 0)
    {
        fileFd_ = resp.fileFd;
        fileSize_ = resp.fileSize;
        fileOffset_ = 0;
        resp.fileFd = -1; // 所有权转移给 Connection，避免 HttpResponse 析构时把 fd 关掉
    }
    else
    {
        outBuffer_ += resp.body;
    }

    closeAfterWrite_ = !keepAlive;
    processing_ = false;
    parser_.reset(); // 为下一个请求（keep-alive 复用连接时）重置状态机
    channel_->enableWrite();
    }

// EPOLLOUT 触发时调用。分两步发送：先把 outBuffer_（响应头 + 文本响应体）
// 发完，再用 sendfile 把文件内容直接从内核文件缓存拷到 socket 缓冲区，
// 全程不经过用户态，这就是"零拷贝"，比 read+write 少了两次内存拷贝。
void Connection::onWrite()
{
    loop_->refreshTimer(fd_, TIMEOUT_MS);

    // 第一步：发送 headers（以及非文件响应的 body）
    while (!outBuffer_.empty())
    {
        ssize_t n = send(fd_, outBuffer_.data(), outBuffer_.size(), 0);
        if (n > 0)
        {
            outBuffer_.erase(0, static_cast<size_t>(n));
        }
        else if (n < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK) return; // 内核发送缓冲区满了，等下次 EPOLLOUT
            if (errno == EINTR) continue;
            LOG_ERROR("send fd=" << fd_ << ": " << strerror(errno));
            loop_->queueClose(fd_);
            return;
        }
    }

    // 第二步：headers 发完了，如果这次响应带文件，用 sendfile 继续发文件内容
    if (fileFd_ >= 0)
    {
        while (fileOffset_ < fileSize_)
        {
            off_t offset = static_cast<off_t>(fileOffset_);
            size_t remain = fileSize_ - fileOffset_;
            ssize_t n = sendfile(fd_, fileFd_, &offset, remain);
            if (n > 0)
            {
                fileOffset_ = static_cast<size_t>(offset);
            }
            else if (n < 0)
            {
                if (errno == EAGAIN || errno == EWOULDBLOCK) return; // 缓冲区满，等下次 EPOLLOUT 继续
                if (errno == EINTR) continue;
                LOG_ERROR("sendfile fd=" << fd_ << ": " << strerror(errno));
                loop_->queueClose(fd_);
                return;
            }
            else
            {
                break; // n == 0，文件读完了（理论上 offset 应该已经等于 fileSize_）
            }
        }
        close(fileFd_);
        fileFd_ = -1;
    }

    // 第三步：整个响应（headers + body/文件）都发完了
    channel_->disableWrite();
    if (closeAfterWrite_)
    {
        // 客户端要求关闭，或者是 HTTP/1.0 短连接：主动关闭
        loop_->queueClose(fd_);
    }
    // 否则是 keep-alive，保留连接等待下一个请求，什么都不用做，
    // onRead 会在下一次数据到来时被 EPOLLIN 触发
}

// ============================================================
// Server：监听 socket，负责 accept 新连接
// ============================================================
// 监听 fd 本身也注册进 epoll（ET 模式思路：用非阻塞 + 循环 accept
// 一次性把 listen 队列里的连接都收完，避免漏掉连接）。
// ============================================================

class Server
{
public:
    Server(EventLoop* loop, int port) : loop_(loop)
    {
        listenfd_ = socket(AF_INET, SOCK_STREAM, 0);
        if (listenfd_ < 0) { LOG_ERROR("socket: " << strerror(errno)); exit(1); }

        int opt = 1;
        // SO_REUSEADDR：服务器重启时可以立刻重新绑定端口，
        // 不用等 TIME_WAIT 状态的旧连接超时释放
        if (setsockopt(listenfd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        {
            LOG_ERROR("setsockopt: " << strerror(errno));
            exit(1);
        }

        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(port);

        if (bind(listenfd_, (struct sockaddr*)&addr, sizeof(addr)) < 0)
        {
            LOG_ERROR("bind: " << strerror(errno));
            close(listenfd_);
            exit(1);
        }

        if (listen(listenfd_, 512) < 0)
        {
            LOG_ERROR("listen: " << strerror(errno));
            close(listenfd_);
            exit(1);
        }

        if (setNonBlocking(listenfd_) < 0)
        {
            close(listenfd_);
            exit(1);
        }

        listenChannel_ = new Channel(loop_, listenfd_);
        listenChannel_->setReadCallback([this]() { onAccept(); });
        listenChannel_->enableRead();

        LOG_INFO("server listening on port " << port);
    }

    ~Server()
    {
        loop_->removeChannel(listenChannel_);
        delete listenChannel_;
        close(listenfd_);
    }

    // EPOLLIN 触发在监听 fd 上，说明有新连接进来。
    // 用 while 循环把 accept 队列一次性掏空，避免 LT 模式下
    // 一次只处理一个连接、剩下的连接要等下一轮 epoll_wait 才被处理。
    void onAccept()
    {
        while (true)
        {
            struct sockaddr_in clientAddr;
            socklen_t len = sizeof(clientAddr);
            int connfd = accept(listenfd_, (struct sockaddr*)&clientAddr, &len);

            if (connfd < 0)
            {
                if (errno == EAGAIN || errno == EWOULDBLOCK) break; // 队列空了，本轮处理完毕
                if (errno == EINTR) continue;
                LOG_ERROR("accept: " << strerror(errno));
                break;
            }

            if (setNonBlocking(connfd) < 0)
            {
                close(connfd);
                continue;
            }

            char ip[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &clientAddr.sin_addr, ip, sizeof(ip));
            LOG_INFO("client connected: fd=" << connfd << " from " << ip << ":" << ntohs(clientAddr.sin_port));

            auto conn = std::make_shared<Connection>(loop_, connfd);
            loop_->addConnection(conn);
        }
    }

private:
    EventLoop* loop_;
    int listenfd_;
    Channel* listenChannel_;
};

// ============================================================
// main
// ============================================================
// 启动顺序：
//   1. 处理命令行参数（是否以守护进程方式运行）
//   2. 注册信号处理（Ctrl+C / kill 优雅退出，忽略 SIGPIPE 避免
//      对端关闭连接时 write 触发的 SIGPIPE 把整个进程杀掉）
//   3. 初始化日志（同步/异步二选一）
//   4. 初始化 MySQL 连接池（复用连接，避免每次请求都重新连库）
//   5. 创建线程池 + 事件循环 + 监听服务，进入主循环
//   6. g_stop 被信号处理函数置位后，主循环退出，做资源清理
// ============================================================

int main(int argc, char* argv[])
{
    bool daemon = false;
    for (int i = 1; i < argc; ++i)
        if (std::string(argv[i]) == "-d") daemon = true;

    // SIGPIPE：客户端已经关闭连接，服务端还往这个 socket 写数据时，
    // 内核会发 SIGPIPE，默认行为是终止进程。这里忽略它，
    // 让 write/send 返回 -1 并置 errno=EPIPE，交给业务逻辑正常处理。
    signal(SIGPIPE, SIG_IGN);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handleSignal;
    sigaction(SIGINT,  &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);

    if (daemon)
    {
        if (daemonize() < 0)
        {
            std::cerr << "daemonize failed" << std::endl;
            return 1;
        }
        // 守护进程模式下没有终端可输出，日志必须落文件，
        // 否则 std::cout 会被扔进 /dev/null，什么都看不到
        Logger::instance().setOutputFile("/tmp/webserver.log");
    }

    Logger::instance().setLevel(LogLevel::INFO);
    Logger::instance().enableAsync(); // 异步日志：业务线程只管往队列里塞，不阻塞在磁盘 IO 上

    LOG_INFO("========== server starting ==========");
    LOG_INFO("pid=" << getpid() << ", daemon=" << (daemon ? "yes" : "no"));

    // 初始化 MySQL 连接池。这里的库名/账号/密码按你本地环境改，
    // 建库建表 SQL 见文末注释。连接池大小 8：小型服务够用，
    // 并发上来了可以调大，但不是越大越好（数据库本身也扛不住太多连接）。
    if (!SqlConnectionPool::instance().init(
            "127.0.0.1", "root", "root", "webserver_db", 3306, 8))
    {
        LOG_ERROR("mysql connection pool init failed, exit");
        return 1;
    }
    LOG_INFO("mysql connection pool ready");

    ThreadPool pool(4); // IO 密集型业务（查库、读文件），线程数不用设太大
    EventLoop loop(&pool);
    Server server(&loop, 8080);

    LOG_INFO("listening on http://0.0.0.0:8080");
    LOG_INFO("connection idle timeout: " << Connection::TIMEOUT_MS << " ms");
    LOG_WARN("this server has NO authentication/HTTPS, do not expose to public network directly");

    loop.loop(); // 阻塞在这里，直到收到 SIGINT/SIGTERM 置位 g_stop

    LOG_INFO("========== server stopped ==========");
    Logger::instance().stop(); // 确保退出前把队列里剩余的日志全部落盘
    return 0;
}

// ============================================================
// 建库建表 SQL（首次运行前手动执行一次）：
//
// CREATE DATABASE webserver_db CHARACTER SET utf8mb4;
// USE webserver_db;
// CREATE TABLE user (
//     id INT PRIMARY KEY AUTO_INCREMENT,
//     username VARCHAR(64) NOT NULL UNIQUE,
//     password VARCHAR(64) NOT NULL
// );
// ============================================================
