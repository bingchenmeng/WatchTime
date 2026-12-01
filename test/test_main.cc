#include <drogon/drogon_test.h>
#include <drogon/drogon.h>
#include <json/json.h>
#include <iostream>
#include <future>
#include <thread>

using namespace drogon;

// ── 测试辅助 ──
static std::string host = "http://127.0.0.1:5555";

inline Json::Value parseBodyOrFail(HttpResponsePtr resp) {
    auto json = resp->getJsonObject();
    if (!json) return Json::Value();
    return *json;
}

// ════════════════════════════════════════════════════════════════
// 1. 媒体库 CRUD
// ════════════════════════════════════════════════════════════════

DROGON_TEST(Media_Create_OK) {
    auto client = HttpClient::newHttpClient(host);
    auto req = HttpRequest::newHttpJsonRequest(Json::Value());
    (*req->getJsonObject())["title"] = "测试剧集 A";
    (*req->getJsonObject())["type"] = "日漫";
    req->setMethod(Post);
    req->setPath("/api/media");

    client->sendRequest(req, [TEST_CTX](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        // Drogon 默认 POST 成功返回 200
        CHECK(resp->getStatusCode() == 200);
        auto body = parseBodyOrFail(resp);
        CHECK(body["id"].asInt() > 0);
    });
}

DROGON_TEST(Media_Create_MissingTitle) {
    auto client = HttpClient::newHttpClient(host);
    auto req = HttpRequest::newHttpJsonRequest(Json::Value());
    req->setMethod(Post);
    req->setPath("/api/media");

    client->sendRequest(req, [TEST_CTX](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        CHECK(resp->getStatusCode() == 400);
        auto body = parseBodyOrFail(resp);
        CHECK(body["message"].asString() == "Title is required");
    });
}

DROGON_TEST(Media_List_OK) {
    auto client = HttpClient::newHttpClient(host);
    auto req = HttpRequest::newHttpRequest();
    req->setMethod(Get);
    req->setPath("/api/media");

    client->sendRequest(req, [TEST_CTX](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        CHECK(resp->getStatusCode() == 200);
        auto body = parseBodyOrFail(resp);
        CHECK(body.isArray());
        CHECK(body.size() >= 1);
    });
}

DROGON_TEST(Media_Get_NotFound) {
    auto client = HttpClient::newHttpClient(host);
    auto req = HttpRequest::newHttpRequest();
    req->setMethod(Get);
    req->setPath("/api/media/99999");

    client->sendRequest(req, [TEST_CTX](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        CHECK(resp->getStatusCode() == 404);
        auto body = parseBodyOrFail(resp);
        CHECK(body["message"].asString() == "Media not found");
    });
}

DROGON_TEST(Media_Update_OK) {
    auto client = HttpClient::newHttpClient(host);
    // 先创建
    auto createReq = HttpRequest::newHttpJsonRequest(Json::Value());
    (*createReq->getJsonObject())["title"] = "待更新剧集";
    createReq->setMethod(Post);
    createReq->setPath("/api/media");

    client->sendRequest(createReq, [TEST_CTX, client](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        auto body = parseBodyOrFail(resp);
        int id = body["id"].asInt();

        // 更新
        auto updateReq = HttpRequest::newHttpJsonRequest(Json::Value());
        (*updateReq->getJsonObject())["title"] = "已更新标题";
        (*updateReq->getJsonObject())["type"] = "电影";
        updateReq->setMethod(Put);
        updateReq->setPath("/api/media/" + std::to_string(id));

        client->sendRequest(updateReq, [TEST_CTX, id](ReqResult r2, HttpResponsePtr resp2) {
            REQUIRE(r2 == ReqResult::Ok);
            CHECK(resp2->getStatusCode() == 200);
            // 验证更新结果
            auto client2 = HttpClient::newHttpClient(host);
            auto getReq = HttpRequest::newHttpRequest();
            getReq->setMethod(Get);
            getReq->setPath("/api/media/" + std::to_string(id));
            client2->sendRequest(getReq, [TEST_CTX, id](ReqResult r3, HttpResponsePtr resp3) {
                REQUIRE(r3 == ReqResult::Ok);
                auto b3 = parseBodyOrFail(resp3);
                CHECK(b3["title"].asString() == "已更新标题");
                CHECK(b3["type"].asString() == "电影");
            });
        });
    });
}

DROGON_TEST(Media_Search) {
    auto client = HttpClient::newHttpClient(host);
    auto req = HttpRequest::newHttpRequest();
    req->setMethod(Get);
    req->setPath("/api/media?search=测试");

    client->sendRequest(req, [TEST_CTX](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        auto body = parseBodyOrFail(resp);
        CHECK(body.isArray());
        for (const auto &item : body)
            CHECK(item["title"].asString().find("测试") != std::string::npos);
    });
}

// ════════════════════════════════════════════════════════════════
// 2. 观看会话
// ════════════════════════════════════════════════════════════════

DROGON_TEST(Watch_StartEnd_OK) {
    auto client = HttpClient::newHttpClient(host);
    // 创建一个媒体用于测试
    auto createReq = HttpRequest::newHttpJsonRequest(Json::Value());
    (*createReq->getJsonObject())["title"] = "会话测试剧";
    createReq->setMethod(Post);
    createReq->setPath("/api/media");

    client->sendRequest(createReq, [TEST_CTX, client](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        auto body = parseBodyOrFail(resp);
        int mediaId = body["id"].asInt();

        // 开始观看
        auto startReq = HttpRequest::newHttpJsonRequest(Json::Value());
        (*startReq->getJsonObject())["mediaId"] = mediaId;
        startReq->setMethod(Post);
        startReq->setPath("/api/watch/start");

        client->sendRequest(startReq, [TEST_CTX, client, mediaId](ReqResult r2, HttpResponsePtr resp2) {
            REQUIRE(r2 == ReqResult::Ok);
            CHECK(resp2->getStatusCode() == 200);
            auto b2 = parseBodyOrFail(resp2);
            int sessionId = b2["sessionId"].asInt();
            CHECK(sessionId > 0);

            // 结束观看
            auto endReq = HttpRequest::newHttpJsonRequest(Json::Value());
            (*endReq->getJsonObject())["sessionId"] = sessionId;
            (*endReq->getJsonObject())["remark"] = "测试备注";
            endReq->setMethod(Post);
            endReq->setPath("/api/watch/end");

            client->sendRequest(endReq, [TEST_CTX, mediaId, sessionId](ReqResult r3, HttpResponsePtr resp3) {
                REQUIRE(r3 == ReqResult::Ok);
                CHECK(resp3->getStatusCode() == 200);

                // 验证历史中能看到这条记录
                auto client2 = HttpClient::newHttpClient(host);
                auto histReq = HttpRequest::newHttpRequest();
                histReq->setMethod(Get);
                histReq->setPath("/api/watch/history");

                client2->sendRequest(histReq, [TEST_CTX, sessionId](ReqResult r4, HttpResponsePtr resp4) {
                    REQUIRE(r4 == ReqResult::Ok);
                    auto b4 = parseBodyOrFail(resp4);
                    CHECK(b4["data"].isArray());
                    bool found = false;
                    for (const auto &rec : b4["data"]) {
                        if (rec["id"].asInt() == sessionId) { found = true; break; }
                    }
                    CHECK(found);
                });
            });
        });
    });
}

DROGON_TEST(Watch_DuplicateStart_Conflict) {
    auto client = HttpClient::newHttpClient(host);
    // 创建媒体
    auto createReq = HttpRequest::newHttpJsonRequest(Json::Value());
    (*createReq->getJsonObject())["title"] = "重复开始测试";
    createReq->setMethod(Post);
    createReq->setPath("/api/media");

    client->sendRequest(createReq, [TEST_CTX, client](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        int mediaId = parseBodyOrFail(resp)["id"].asInt();

        // 第一次开始
        auto s1 = HttpRequest::newHttpJsonRequest(Json::Value());
        (*s1->getJsonObject())["mediaId"] = mediaId;
        s1->setMethod(Post);
        s1->setPath("/api/watch/start");

        client->sendRequest(s1, [TEST_CTX, client, mediaId](ReqResult r2, HttpResponsePtr resp2) {
            REQUIRE(r2 == ReqResult::Ok);

            // 第二次开始 → 应 409
            auto s2 = HttpRequest::newHttpJsonRequest(Json::Value());
            (*s2->getJsonObject())["mediaId"] = mediaId;
            s2->setMethod(Post);
            s2->setPath("/api/watch/start");

            client->sendRequest(s2, [TEST_CTX](ReqResult r3, HttpResponsePtr resp3) {
                REQUIRE(r3 == ReqResult::Ok);
                CHECK(resp3->getStatusCode() == 409);
                auto b3 = parseBodyOrFail(resp3);
                CHECK(b3["message"].asString().find("active") != std::string::npos);
            });
        });
    });
}

DROGON_TEST(Watch_End_NotActive) {
    auto client = HttpClient::newHttpClient(host);
    auto req = HttpRequest::newHttpJsonRequest(Json::Value());
    (*req->getJsonObject())["sessionId"] = 99999;
    req->setMethod(Post);
    req->setPath("/api/watch/end");

    client->sendRequest(req, [TEST_CTX](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        // sessionId=99999 不存在 → 404
        CHECK(resp->getStatusCode() == 404);
        auto body = parseBodyOrFail(resp);
        CHECK(body["message"].asString().find("Active session") != std::string::npos);
    });
}

DROGON_TEST(Watch_Active_API) {
    auto client = HttpClient::newHttpClient(host);
    auto req = HttpRequest::newHttpRequest();
    req->setMethod(Get);
    req->setPath("/api/watch/active");

    client->sendRequest(req, [TEST_CTX](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        // Should return null or a valid session — either is OK
        CHECK(resp->getStatusCode() == 200);
    });
}

// ════════════════════════════════════════════════════════════════
// 3. 统计
// ════════════════════════════════════════════════════════════════

DROGON_TEST(Statistics_Today_OK) {
    auto client = HttpClient::newHttpClient(host);
    auto req = HttpRequest::newHttpRequest();
    req->setMethod(Get);
    req->setPath("/api/statistics/today");

    client->sendRequest(req, [TEST_CTX](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        auto body = parseBodyOrFail(resp);
        CHECK(body["duration"].isInt());
        CHECK(body["count"].isInt());
        CHECK(body["duration"].asInt() >= 0);
        CHECK(body["count"].asInt() >= 0);
    });
}

DROGON_TEST(Statistics_Media_OK) {
    auto client = HttpClient::newHttpClient(host);
    auto req = HttpRequest::newHttpRequest();
    req->setMethod(Get);
    req->setPath("/api/statistics/media");

    client->sendRequest(req, [TEST_CTX](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        auto body = parseBodyOrFail(resp);
        CHECK(body.isArray());
        if (body.size() > 0) {
            CHECK(body[0]["id"].isInt());
            CHECK(body[0]["totalDuration"].isInt());
            CHECK(body[0]["progressPercent"].isInt());
        }
    });
}

// ════════════════════════════════════════════════════════════════
// 4. 仪表板
// ════════════════════════════════════════════════════════════════

DROGON_TEST(Dashboard_OK) {
    auto client = HttpClient::newHttpClient(host);
    auto req = HttpRequest::newHttpRequest();
    req->setMethod(Get);
    req->setPath("/api/dashboard");

    client->sendRequest(req, [TEST_CTX](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        auto body = parseBodyOrFail(resp);
        CHECK(body["todayMinutes"].isInt());
        CHECK(body["weekMinutes"].isInt());
        CHECK(body["monthMinutes"].isInt());
        CHECK(body["currentStreak"].isInt());
        CHECK(body["todayMinutes"].asInt() >= 0);
        CHECK(body["currentStreak"].asInt() >= 0);
    });
}

// ════════════════════════════════════════════════════════════════
// 5. 边缘情况
// ════════════════════════════════════════════════════════════════

DROGON_TEST(Media_Delete_OK) {
    auto client = HttpClient::newHttpClient(host);
    // 创建临时媒体
    auto createReq = HttpRequest::newHttpJsonRequest(Json::Value());
    (*createReq->getJsonObject())["title"] = "待删除测试";
    createReq->setMethod(Post);
    createReq->setPath("/api/media");

    client->sendRequest(createReq, [TEST_CTX, client](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        int id = parseBodyOrFail(resp)["id"].asInt();

        // 删除
        auto delReq = HttpRequest::newHttpRequest();
        delReq->setMethod(Delete);
        delReq->setPath("/api/media/" + std::to_string(id));
        client->sendRequest(delReq, [TEST_CTX, client, id](ReqResult r2, HttpResponsePtr resp2) {
            REQUIRE(r2 == ReqResult::Ok);
            CHECK(resp2->getStatusCode() == 200);

            // 确认被删除
            auto getReq = HttpRequest::newHttpRequest();
            getReq->setMethod(Get);
            getReq->setPath("/api/media/" + std::to_string(id));
            client->sendRequest(getReq, [TEST_CTX](ReqResult r3, HttpResponsePtr resp3) {
                REQUIRE(r3 == ReqResult::Ok);
                CHECK(resp3->getStatusCode() == 404);
            });
        });
    });
}

DROGON_TEST(Media_InvalidParams) {
    auto client = HttpClient::newHttpClient(host);

    // status 无效
    auto req = HttpRequest::newHttpJsonRequest(Json::Value());
    (*req->getJsonObject())["title"] = "测试";
    (*req->getJsonObject())["status"] = "invalid_status";
    req->setMethod(Post);
    req->setPath("/api/media");

    client->sendRequest(req, [TEST_CTX, client](ReqResult result, HttpResponsePtr resp) {
        REQUIRE(result == ReqResult::Ok);
        CHECK(resp->getStatusCode() == 400);
        auto body = parseBodyOrFail(resp);
        CHECK(!body["message"].asString().empty());
    });
}

int main(int argc, char **argv) {
    // 加载配置，测试服务器自带监听 :5555
    app().loadConfigFile("../config.json");

    std::promise<void> p;
    auto f = p.get_future();
    std::thread t([&]() {
        app().getLoop()->queueInLoop([&]() { p.set_value(); });
        app().run();
    });
    f.get();

    int status = test::run(argc, argv);

    app().getLoop()->queueInLoop([]() { app().quit(); });
    t.join();
    return status;
}
