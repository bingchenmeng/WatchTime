#include <drogon/drogon.h>
#include <filesystem>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#endif

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
#else
int main() {
#endif
    // Support running from project root: ./WatchTime  or  ./build/WatchTime
    const char *configEnv = std::getenv("WATCHTIME_CONFIG_PATH");
    const std::filesystem::path config = configEnv
        ? std::filesystem::path(configEnv)
        : (std::filesystem::exists("config.json")
            ? std::filesystem::path("config.json")
            : std::filesystem::path("../config.json"));
    if (!std::filesystem::exists(config)) {
        LOG_ERROR << "config.json not found. Run from project root or build/ directory.";
        return 1;
    }
    drogon::app().loadConfigFile(config.string());
    // Allow the separately hosted GitHub Pages frontend to call this API.
    drogon::app().registerPostHandlingAdvice([](const drogon::HttpRequestPtr &, const drogon::HttpResponsePtr &resp) {
        resp->addHeader("Access-Control-Allow-Origin", "*");
        resp->addHeader("Access-Control-Allow-Methods", "GET,POST,PUT,DELETE,OPTIONS");
        resp->addHeader("Access-Control-Allow-Headers", "Content-Type");
    });
    drogon::app().registerPreRoutingAdvice([](const drogon::HttpRequestPtr &req, drogon::AdviceCallback &&callback, drogon::AdviceChainCallback &&chain) {
        if (req->method() == drogon::Options) {
            auto response = drogon::HttpResponse::newHttpResponse();
            response->addHeader("Access-Control-Allow-Origin", "*");
            response->addHeader("Access-Control-Allow-Methods", "GET,POST,PUT,DELETE,OPTIONS");
            response->addHeader("Access-Control-Allow-Headers", "Content-Type");
            callback(response);
            return;
        }
        chain();
    });

    // —— 启动后初始化数据库 ——
    // SQLite 默认不启用外键约束，需在每连接上执行一次 PRAGMA。
    drogon::app().registerBeginningAdvice([]() {
        auto db = drogon::app().getDbClient("default");
        if (db) {
            db->execSqlAsync("ALTER TABLE media ADD COLUMN memory_written_at DATETIME", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("ALTER TABLE media ADD COLUMN rating INTEGER", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("ALTER TABLE watch_session ADD COLUMN mood TEXT NOT NULL DEFAULT ''", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("ALTER TABLE watch_session ADD COLUMN location TEXT NOT NULL DEFAULT ''", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("ALTER TABLE watch_session ADD COLUMN companions TEXT NOT NULL DEFAULT ''", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("ALTER TABLE watch_session ADD COLUMN tags TEXT NOT NULL DEFAULT ''", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("ALTER TABLE watch_session ADD COLUMN favorite_character TEXT NOT NULL DEFAULT ''", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("ALTER TABLE watch_session ADD COLUMN memorable_scene TEXT NOT NULL DEFAULT ''", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("ALTER TABLE watch_session ADD COLUMN summary TEXT NOT NULL DEFAULT ''", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("ALTER TABLE watch_session ADD COLUMN rating INTEGER", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("ALTER TABLE watch_session ADD COLUMN spoiler INTEGER NOT NULL DEFAULT 0", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("ALTER TABLE watch_session ADD COLUMN time_source TEXT NOT NULL DEFAULT 'actual'", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("CREATE TABLE IF NOT EXISTS viewing_history (id INTEGER PRIMARY KEY AUTOINCREMENT, media_id INTEGER NOT NULL, watched_date TEXT NOT NULL, created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP, updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP, UNIQUE(media_id, watched_date), FOREIGN KEY(media_id) REFERENCES media(id) ON DELETE CASCADE)", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("CREATE INDEX IF NOT EXISTS idx_history_media_date ON viewing_history(media_id, watched_date DESC)", [](const drogon::orm::Result &) {}, [](const drogon::orm::DrogonDbException &) {});
            db->execSqlAsync("PRAGMA foreign_keys = ON", 
                [](const drogon::orm::Result &) {
                    LOG_INFO << "✓ Foreign keys enabled";
                },
                [](const drogon::orm::DrogonDbException &e) {
                    LOG_WARN << "Failed to enable foreign keys: " << e.base().what();
                });
        }
    });

    LOG_INFO << "WatchTime server starting on :5555";
    drogon::app().run();
    return 0;
}
