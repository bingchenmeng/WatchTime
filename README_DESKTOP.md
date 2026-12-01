# WatchTime Personal Desktop App

WatchTime 当前定位为**单用户本地桌面软件**，不是网站或 SaaS 产品。

## 当前 v1 运行方式

项目暂时采用“本地应用服务 + 浏览器窗口”的轻量形态：后端和前端都在本机运行，只监听 `127.0.0.1`，数据保存在用户自己的数据目录。

```bash
./start-watchtime.sh
```

然后打开终端输出的本地地址：

```text
http://127.0.0.1:5555
```

默认数据目录：

```text
~/.local/share/watchtime/
```

其中包含：

- `watch_time.db`：个人数据库
- `uploads/`：本地上传资源
- `config.json`：运行时配置

可通过环境变量调整：

```bash
WATCHTIME_DATA_DIR=/path/to/data ./start-watchtime.sh
WATCHTIME_PORT=5566 ./start-watchtime.sh
```

## 设计边界

- 不依赖云端账号
- 不开放公网监听
- 不需要登录、权限、租户或多用户系统
- 数据默认只保存在本机
- 数据库可直接备份、复制和迁移
- 未来如需原生窗口，可在这个本地运行核心之上增加轻量桌面壳
