#include "WatchController.h"
#include <drogon/drogon.h>
#include <algorithm>
#include <string>

namespace {
using Callback = std::function<void(const drogon::HttpResponsePtr &)>;

// ── 统一错误响应：{"message": "..."} ──
HttpResponsePtr fail(HttpStatusCode status, const std::string &message)
{
    Json::Value body;
    body["message"] = message;
    auto resp = HttpResponse::newHttpJsonResponse(body);
    resp->setStatusCode(status);
    return resp;
}

// ── 行 → JSON（media） ──
Json::Value mediaValue(const drogon::orm::Row &row)
{
    Json::Value v;
    v["id"]             = row["id"].as<int>();
    v["title"]          = row["title"].as<std::string>();
    v["type"]           = row["type"].as<std::string>();
    v["cover"]          = row["cover"].as<std::string>();
    v["description"]    = row["description"].as<std::string>();
    v["totalEpisodes"]  = row["total_episodes"].isNull() ? Json::Value(Json::nullValue)
                                                             : Json::Value(row["total_episodes"].as<int>());
    v["episodeDuration"]= row["episode_duration"].isNull() ? Json::Value(Json::nullValue)
                                                             : Json::Value(row["episode_duration"].as<int>());
    v["status"]         = row["status"].as<std::string>();
    v["notes"]          = row["notes"].as<std::string>();
    v["memoryWrittenAt"] = row["memory_written_at"].isNull() ? Json::Value(Json::nullValue) : Json::Value(row["memory_written_at"].as<std::string>());
    v["rating"] = row["rating"].isNull() ? Json::Value(Json::nullValue) : Json::Value(row["rating"].as<int>());
    v["createdAt"]      = row["created_at"].as<std::string>();
    v["updatedAt"]      = row["updated_at"].as<std::string>();
    return v;
}

// ── 行 → JSON（watch_session） ──
Json::Value sessionValue(const drogon::orm::Row &row)
{
    Json::Value v;
    v["id"]         = row["id"].as<int>();
    v["mediaId"]    = row["media_id"].as<int>();
    v["startTime"]  = row["start_time"].as<std::string>();
    v["endTime"]    = row["end_time"].isNull() ? Json::Value(Json::nullValue)
                                                 : Json::Value(row["end_time"].as<std::string>());
    v["duration"]   = row["duration"].isNull() ? Json::Value(Json::nullValue)
                                                 : Json::Value(row["duration"].as<int>());
    v["timeSource"] = row["time_source"].isNull() ? "actual" : row["time_source"].as<std::string>();
    v["episodeFrom"]= row["episode_from"].isNull() ? Json::Value(Json::nullValue)
                                                     : Json::Value(row["episode_from"].as<int>());
    v["episodeTo"]  = row["episode_to"].isNull() ? Json::Value(Json::nullValue)
                                                   : Json::Value(row["episode_to"].as<int>());
    v["remark"] = row["remark"].isNull() ? "" : row["remark"].as<std::string>();
    v["mood"] = row["mood"].isNull() ? "" : row["mood"].as<std::string>();
    v["location"] = row["location"].isNull() ? "" : row["location"].as<std::string>();
    v["companions"] = row["companions"].isNull() ? "" : row["companions"].as<std::string>();
    v["tags"] = row["tags"].isNull() ? "" : row["tags"].as<std::string>();
    v["favoriteCharacter"] = row["favorite_character"].isNull() ? "" : row["favorite_character"].as<std::string>();
    v["memorableScene"] = row["memorable_scene"].isNull() ? "" : row["memorable_scene"].as<std::string>();
    v["summary"] = row["summary"].isNull() ? "" : row["summary"].as<std::string>();
    v["rating"] = row["rating"].isNull() ? Json::Value(Json::nullValue) : Json::Value(row["rating"].as<int>());
    v["spoiler"] = row["spoiler"].isNull() ? 0 : row["spoiler"].as<int>();
    return v;
}

// ── 校验辅助 ──
bool positive(const Json::Value &v) { return v.isInt() && v.asInt() > 0; }
bool nonNegative(const Json::Value &v) { return v.isNull() || (v.isInt() && v.asInt() >= 0) || v.isUInt(); }
bool validStatus(const std::string &s) {
    return s == "want_to_watch" || s == "watching" || s == "completed";
}
}  // namespace

// ═══════════════════════════════════════════════════
// 媒体库 CRUD
// ═══════════════════════════════════════════════════

void WatchController::listMedia(const HttpRequestPtr &req, Callback &&cb)
{
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    auto keyword = req->getParameter("search");
    auto status = req->getParameter("status");
    auto success = [cb](const orm::Result &rows) {
        Json::Value arr(Json::arrayValue);
        for (const auto &r : rows) arr.append(mediaValue(r));
        cb(HttpResponse::newHttpJsonResponse(arr));
    };
    auto error = [cb](const orm::DrogonDbException &) {
        cb(fail(k500InternalServerError, "Unable to list media"));
    };

    std::string sql = "SELECT * FROM media WHERE 1=1";
    std::vector<std::string> params;

    if (!keyword.empty()) {
        sql += " AND title LIKE ?";
        params.push_back("%" + keyword + "%");
    }
    if (!status.empty() && validStatus(status)) {
        sql += " AND status = ?";
        params.push_back(status);
    }

    sql += " ORDER BY updated_at DESC,id DESC";

    if (params.empty())
        db->execSqlAsync(sql, success, error);
    else if (params.size() == 1)
        db->execSqlAsync(sql, success, error, params[0]);
    else
        db->execSqlAsync(sql, success, error, params[0], params[1]);
}

void WatchController::getMedia(const HttpRequestPtr &, Callback &&cb, int id)
{
    if (id <= 0) { cb(fail(k400BadRequest, "Invalid media id")); return; }
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync("SELECT * FROM media WHERE id=?",
        [cb](const orm::Result &r) {
            if (r.empty()) cb(fail(k404NotFound, "Media not found"));
            else cb(HttpResponse::newHttpJsonResponse(mediaValue(r[0])));
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get media")); },
        id);
}

void WatchController::createMedia(const HttpRequestPtr &req, Callback &&cb)
{
    auto json = req->getJsonObject();
    if (!json) { cb(fail(k400BadRequest, "Request body must be JSON")); return; }

    // —— 字段校验 ——
    auto &t = (*json)["title"];
    if (!t.isString() || t.asString().empty()) {
        cb(fail(k400BadRequest, "Title is required")); return;
    }
    if (json->isMember("type") && !(*json)["type"].isString()) {
        cb(fail(k400BadRequest, "Type must be a string")); return;
    }
    if (json->isMember("status")) {
        auto &s = (*json)["status"];
        if (!s.isString() || !validStatus(s.asString())) {
            cb(fail(k400BadRequest, "Status must be one of: want_to_watch, watching, completed")); return;
        }
    }
    if (!nonNegative(json->get("totalEpisodes", Json::nullValue))) {
        cb(fail(k400BadRequest, "totalEpisodes must be non-negative")); return;
    }
    if (!nonNegative(json->get("episodeDuration", Json::nullValue))) {
        cb(fail(k400BadRequest, "episodeDuration must be non-negative")); return;
    }

    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    std::string titleStr = t.asString();
    std::string typeStr = json->get("type", "Other").asString();
    std::string coverStr = json->get("cover", "").asString();
    std::string descStr = json->get("description", "").asString();
    int totalEp = json->get("totalEpisodes", 0).asInt();
    int epDur = json->get("episodeDuration", 0).asInt();
    std::string statusStr = json->get("status", "want_to_watch").asString();

    // 幂等：同标题存在则更新，否则新建
    auto onDup = [cb, db, titleStr, typeStr, coverStr, descStr, totalEp, epDur, statusStr]() {
        db->execSqlAsync(
            "SELECT id FROM media WHERE LOWER(title)=LOWER(?)",
            [cb, db, titleStr, typeStr, coverStr, descStr, totalEp, epDur, statusStr](const orm::Result &rows) {
                if (!rows.empty()) {
                    // 已存在 → 更新
                    int existingId = rows[0]["id"].as<int>();
                    db->execSqlAsync(
                        "UPDATE media SET type=?,cover=?,description=?,notes=?,"
                        "total_episodes=NULLIF(?,0),episode_duration=NULLIF(?,0),"
                        "status=?,updated_at=CURRENT_TIMESTAMP WHERE id=?",
                        [cb, existingId](const orm::Result &) {
                            Json::Value v; v["id"] = existingId; v["updated"] = true;
                            cb(HttpResponse::newHttpJsonResponse(v));
                        },
                        [cb](const orm::DrogonDbException &) { cb(fail(k400BadRequest, "Unable to update media")); },
                        typeStr, coverStr, descStr, "", totalEp, epDur, statusStr, existingId);
                } else {
                    // 不存在 → 新建
                    db->execSqlAsync(
                        "INSERT INTO media(title,type,cover,description,total_episodes,episode_duration,status,notes) "
                        "VALUES(?,?,?,?,NULLIF(?,0),NULLIF(?,0),?,?)",
                        [cb](const orm::Result &r) {
                            Json::Value v; v["id"] = static_cast<Json::Int64>(r.insertId()); v["updated"] = false;
                            cb(HttpResponse::newHttpJsonResponse(v));
                        },
                        [cb](const orm::DrogonDbException &) { cb(fail(k400BadRequest, "Unable to create media")); },
                        titleStr, typeStr, coverStr, descStr, totalEp, epDur, statusStr, "");
                }
            },
            [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to check duplicate")); },
            titleStr);
    };

    onDup();
}

void WatchController::updateMedia(const HttpRequestPtr &req, Callback &&cb, int id)
{
    if (id <= 0) { cb(fail(k400BadRequest, "Invalid media id")); return; }
    auto json = req->getJsonObject();
    if (!json) { cb(fail(k400BadRequest, "Request body must be JSON")); return; }

    auto &t = (*json)["title"];
    if (!t.isString() || t.asString().empty()) {
        cb(fail(k400BadRequest, "Title is required")); return;
    }
    if (json->isMember("type") && !(*json)["type"].isString()) {
        cb(fail(k400BadRequest, "Type must be a string")); return;
    }
    if (json->isMember("status")) {
        auto &s = (*json)["status"];
        if (!s.isString() || !validStatus(s.asString())) {
            cb(fail(k400BadRequest, "Status must be one of: want_to_watch, watching, completed")); return;
        }
    }
    if (!nonNegative(json->get("totalEpisodes", Json::nullValue))) {
        cb(fail(k400BadRequest, "totalEpisodes must be non-negative")); return;
    }
    if (!nonNegative(json->get("episodeDuration", Json::nullValue))) {
        cb(fail(k400BadRequest, "episodeDuration must be non-negative")); return;
    }

    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync(
        "UPDATE media SET title=?,type=?,cover=?,description=?,notes=?,memory_written_at=NULLIF(?,''),rating=NULLIF(?,0),"
        "total_episodes=NULLIF(?,0),episode_duration=NULLIF(?,0),status=?,updated_at=CURRENT_TIMESTAMP WHERE id=?",
        [cb](const orm::Result &r) {
            if (r.affectedRows() == 0) cb(fail(k404NotFound, "Media not found"));
            else cb(HttpResponse::newHttpJsonResponse(Json::Value("updated")));
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k400BadRequest, "Unable to update media")); },
        t.asString(),
        json->get("type", "Other").asString(),
        json->get("cover", "").asString(),
        json->get("description", "").asString(),
        json->get("notes", "").asString(),
        json->get("memoryWrittenAt", "").asString(),
        json->get("rating", 0).asInt(),
        json->get("totalEpisodes", 0).asInt(),
        json->get("episodeDuration", 0).asInt(),
        json->get("status", "want_to_watch").asString(),
        id);
}

void WatchController::deleteMedia(const HttpRequestPtr &, Callback &&cb, int id)
{
    if (id <= 0) { cb(fail(k400BadRequest, "Invalid media id")); return; }
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync("DELETE FROM media WHERE id=?",
        [cb](const orm::Result &r) {
            if (r.affectedRows() == 0) cb(fail(k404NotFound, "Media not found"));
            else cb(HttpResponse::newHttpJsonResponse(Json::Value("deleted")));
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to delete media")); },
        id);
}

// ═══════════════════════════════════════════════════
// 智能填充（通过 TVMaze 查询剧集数和单集时长）
// ═══════════════════════════════════════════════════

void WatchController::autoFillMedia(const HttpRequestPtr &req, Callback &&cb)
{
    auto title = req->getParameter("title");
    auto englishTitle = req->getParameter("englishTitle");
    if (title.empty() && englishTitle.empty()) {
        cb(fail(k400BadRequest, "title or englishTitle required"));
        return;
    }

    auto client = HttpClient::newHttpClient("https://api.tvmaze.com");
    auto searchReq = HttpRequest::newHttpRequest();
    searchReq->setMethod(Get);
    searchReq->setPath("/search/shows");
    searchReq->setParameter("q", englishTitle.empty() ? title : englishTitle);

    auto respondEmpty = [cb] {
        Json::Value v(Json::objectValue);
        v["episodeDuration"] = Json::Value(Json::nullValue);
        v["totalEpisodes"] = Json::Value(Json::nullValue);
        v["cover"] = Json::Value(Json::nullValue);
        cb(HttpResponse::newHttpJsonResponse(v));
    };

    client->sendRequest(searchReq,
        [cb, client, respondEmpty](ReqResult result, const HttpResponsePtr &resp) {
            if (result != ReqResult::Ok || !resp->getJsonObject()) {
                respondEmpty();
                return;
            }
            auto &arr = *resp->getJsonObject();
            if (arr.empty() || !arr[0u].isMember("show")) {
                respondEmpty();
                return;
            }
            auto &show = arr[0u]["show"];
            int showId = show["id"].asInt();
            int avgR = show["averageRuntime"].isNull() ? 0 : show["averageRuntime"].asInt();
            int rawR = show["runtime"].isNull() ? 0 : show["runtime"].asInt();
            int runtime = avgR > 0 ? avgR : rawR;

            // 提取封面 URL（image.medium）
            std::string coverUrl;
            if (show.isMember("image") && !show["image"].isNull() && show["image"].isMember("medium")) {
                auto &im = show["image"]["medium"];
                if (im.isString()) coverUrl = im.asString();
            }

            // 获取剧集列表（计算总集数）
            auto epReq = HttpRequest::newHttpRequest();
            epReq->setMethod(Get);
            epReq->setPath("/shows/" + std::to_string(showId) + "/episodes");

            client->sendRequest(epReq,
                [cb, runtime, coverUrl](ReqResult epResult, const HttpResponsePtr &epResp) {
                    Json::Value v(Json::objectValue);
                    v["episodeDuration"] = runtime > 0 ? runtime : Json::Value(Json::nullValue);
                    v["cover"] = coverUrl.empty() ? Json::Value(Json::nullValue) : Json::Value(coverUrl);

                    if (epResult == ReqResult::Ok && epResp->getJsonObject()) {
                        int total = static_cast<int>(epResp->getJsonObject()->size());
                        v["totalEpisodes"] = total > 0 ? total : Json::Value(Json::nullValue);
                    } else {
                        v["totalEpisodes"] = Json::Value(Json::nullValue);
                    }
                    cb(HttpResponse::newHttpJsonResponse(v));
                });
        });
}

// ═══════════════════════════════════════════════════
// 回忆、报告
// ═══════════════════════════════════════════════════

void WatchController::getRandomMemory(const HttpRequestPtr &, Callback &&cb)
{
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync(
        "SELECT m.id,m.title,m.cover,m.notes,m.total_episodes,m.episode_duration,"
        "COALESCE(m.total_episodes,0)*COALESCE(m.episode_duration,0) total_min "
        "FROM media m WHERE m.status='completed' AND m.notes != '' "
        "ORDER BY RANDOM() LIMIT 1",
        [cb, db](const orm::Result &rows) {
            if (!rows.empty()) {
                const auto &r = rows[0];
                Json::Value v;
                v["id"] = r["id"].as<int>();
                v["title"] = r["title"].as<std::string>();
                v["cover"] = r["cover"].as<std::string>();
                v["notes"] = r["notes"].as<std::string>();
                v["totalDuration"] = r["total_min"].as<int>();
                cb(HttpResponse::newHttpJsonResponse(v));
                return;
            }
            // 没有带笔记的，随机选一个完成的
            db->execSqlAsync(
                "SELECT m.id,m.title,m.cover,m.notes,m.total_episodes,m.episode_duration,"
                "COALESCE(m.total_episodes,0)*COALESCE(m.episode_duration,0) total_min "
                "FROM media m WHERE m.status='completed' ORDER BY RANDOM() LIMIT 1",
                [cb](const orm::Result &r2) {
                    if (r2.empty()) { Json::Value n(Json::nullValue); cb(HttpResponse::newHttpJsonResponse(n)); return; }
                    const auto &r = r2[0];
                    Json::Value v;
                    v["id"] = r["id"].as<int>();
                    v["title"] = r["title"].as<std::string>();
                    v["cover"] = r["cover"].as<std::string>();
                    v["notes"] = r["notes"].as<std::string>();
                    v["totalDuration"] = r["total_min"].as<int>();
                    cb(HttpResponse::newHttpJsonResponse(v));
                },
                [cb](const orm::DrogonDbException &) { Json::Value n(Json::nullValue); cb(HttpResponse::newHttpJsonResponse(n)); });
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get random memory")); });
}

// ═══════════════════════════════════════════════════
// 观看会话
// ═══════════════════════════════════════════════════

void WatchController::startWatching(const HttpRequestPtr &req, Callback &&cb)
{
    auto json = req->getJsonObject();
    if (!json) { cb(fail(k400BadRequest, "Request body must be JSON")); return; }
    if (!positive((*json)["mediaId"])) {
        cb(fail(k400BadRequest, "mediaId must be a positive integer")); return;
    }
    if (json->isMember("episode") && !positive((*json)["episode"])) {
        cb(fail(k400BadRequest, "episode must be a positive integer")); return;
    }

    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    int mediaId = (*json)["mediaId"].asInt();
    db->execSqlAsync(
        "INSERT INTO watch_session(media_id,start_time,episode_from) "
        "SELECT ?,CURRENT_TIMESTAMP,NULLIF(?,0) "
        "WHERE EXISTS(SELECT 1 FROM media WHERE id=?) "
        "AND NOT EXISTS(SELECT 1 FROM watch_session WHERE end_time IS NULL)",
        [cb, db, mediaId](const orm::Result &r) {
            if (r.affectedRows() > 0) {
                // 自动更新媒体状态为 watching
                db->execSqlAsync(
                    "UPDATE media SET status='watching',updated_at=CURRENT_TIMESTAMP "
                    "WHERE id=? AND status NOT IN ('watching','completed')",
                    [cb, r](const orm::Result &) {
                        Json::Value v; v["sessionId"] = static_cast<Json::Int64>(r.insertId());
                        cb(HttpResponse::newHttpJsonResponse(v));
                    },
                    [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to update status")); },
                    mediaId);
                return;
            }
            db->execSqlAsync(
                "SELECT EXISTS(SELECT 1 FROM media WHERE id=?) me, EXISTS(SELECT 1 FROM watch_session WHERE end_time IS NULL) ac",
                [cb](const orm::Result &ck) {
                    if (ck[0]["ac"].as<int>()) cb(fail(k409Conflict, "Another session is already active"));
                    else cb(fail(k404NotFound, "Media not found"));
                },
                [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to start watching")); },
                mediaId);
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to start watching")); },
        mediaId, json->get("episode", 0).asInt(), mediaId);
}

void WatchController::endWatching(const HttpRequestPtr &req, Callback &&cb)
{
    auto json = req->getJsonObject();
    if (!json) { cb(fail(k400BadRequest, "Request body must be JSON")); return; }
    if (!positive((*json)["sessionId"])) {
        cb(fail(k400BadRequest, "sessionId must be a positive integer")); return;
    }
    if (json->isMember("episode") && !nonNegative((*json)["episode"])) {
        cb(fail(k400BadRequest, "episode must be non-negative")); return;
    }

    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    int sid = (*json)["sessionId"].asInt();
    int ep  = json->get("episode", 0).asInt();
    db->execSqlAsync(
        "UPDATE watch_session SET "
        "end_time=CURRENT_TIMESTAMP,"
        "duration=MAX(1,CAST((julianday(CURRENT_TIMESTAMP)-julianday(start_time))*1440+0.5 AS INTEGER)),"
        "episode_to=NULLIF(?,0) " 
        "WHERE id=? AND end_time IS NULL "
        "AND (episode_from IS NULL OR ?=0 OR ? >= episode_from)",
        [cb, db, sid](const orm::Result &r) {
            if (r.affectedRows() == 0) {
                cb(fail(k404NotFound, "Active session not found, or episode < episode_from"));
                return;
            }
            // 自动完成判定
            db->execSqlAsync(
                "UPDATE media SET status='completed',updated_at=CURRENT_TIMESTAMP "
                "WHERE id=(SELECT media_id FROM watch_session WHERE id=?) "
                "AND total_episodes>0 "
                "AND (SELECT MAX(MAX(COALESCE(episode_to,0),COALESCE(episode_from,0))) "
                "FROM watch_session WHERE media_id=(SELECT media_id FROM watch_session WHERE id=?) "
                "AND end_time IS NOT NULL) >= total_episodes",
                [cb, db, sid](const orm::Result &upd) {
                    if (upd.affectedRows() == 0) {
                        cb(HttpResponse::newHttpJsonResponse(Json::Value("ended")));
                        return;
                    }
                    // 刚完成 — 返回庆典数据
                    db->execSqlAsync(
                        "SELECT m.id,m.title,m.cover,m.total_episodes,"
                        "COALESCE(m.total_episodes,0)*COALESCE(m.episode_duration,0) total_min "
                        "FROM media m WHERE m.id=(SELECT media_id FROM watch_session WHERE id=?)",
                        [cb, sid](const orm::Result &cel) {
                            Json::Value v;
                            v["sessionId"] = sid;
                            v["completed"] = true;
                            v["title"] = cel[0]["title"].as<std::string>();
                            v["episodes"] = cel[0]["total_episodes"].isNull() ? 0 : cel[0]["total_episodes"].as<int>();
                            v["duration"] = cel[0]["total_min"].as<int>();
                            v["id"] = cel[0]["id"].as<int>();
                            cb(HttpResponse::newHttpJsonResponse(v));
                        },
                        [cb](const orm::DrogonDbException &) { cb(HttpResponse::newHttpJsonResponse(Json::Value("ended"))); },
                        sid);
                },
                [cb](const orm::DrogonDbException &) { cb(fail(k400BadRequest, "Unable to update media status")); },
                sid, sid);
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to end watching")); },
        ep, sid, ep, ep);
}

void WatchController::getActiveWatching(const HttpRequestPtr &, Callback &&cb)
{
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync(
        "SELECT ws.*,m.title FROM watch_session ws JOIN media m ON m.id=ws.media_id "
        "WHERE ws.end_time IS NULL ORDER BY ws.start_time DESC LIMIT 1",
        [cb](const orm::Result &rows) {
            if (rows.empty()) {
                Json::Value nullVal(Json::nullValue);
                cb(HttpResponse::newHttpJsonResponse(nullVal));
            } else {
                auto v = sessionValue(rows[0]);
                v["title"] = rows[0]["title"].as<std::string>();
                cb(HttpResponse::newHttpJsonResponse(v));
            }
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get active")); });
}

void WatchController::getHistory(const HttpRequestPtr &req, Callback &&cb)
{
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    int page = 1, size = 20;
    try {
        auto p = req->getParameter("page");
        auto s = req->getParameter("size");
        if (!p.empty()) { int v = std::stoi(p); if (v < 1) { cb(fail(k400BadRequest, "page >= 1")); return; } page = v; }
        if (!s.empty()) { int v = std::stoi(s); if (v < 1 || v > 100) { cb(fail(k400BadRequest, "size 1-100")); return; } size = v; }
    } catch (...) { cb(fail(k400BadRequest, "Invalid pagination parameters")); return; }

    db->execSqlAsync(
        "SELECT ws.*,m.title FROM watch_session ws JOIN media m ON m.id=ws.media_id "
        "ORDER BY ws.start_time DESC LIMIT ? OFFSET ?",
        [cb, page, size](const orm::Result &rows) {
            Json::Value body;
            body["page"] = page;
            body["size"] = size;
            body["data"] = Json::arrayValue;
            for (const auto &r : rows) {
                auto v = sessionValue(r);
                v["title"] = r["title"].as<std::string>();
                body["data"].append(v);
            }
            cb(HttpResponse::newHttpJsonResponse(body));
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get history")); },
        size, (page - 1) * size);
}

void WatchController::getMediaSessions(const HttpRequestPtr &, Callback &&cb, int id)
{
    if (id <= 0) { cb(fail(k400BadRequest, "Invalid media id")); return; }
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync("SELECT * FROM watch_session WHERE media_id=? ORDER BY start_time DESC",
        [cb](const orm::Result &rows) {
            Json::Value arr(Json::arrayValue);
            for (const auto &r : rows) arr.append(sessionValue(r));
            cb(HttpResponse::newHttpJsonResponse(arr));
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get sessions")); },
        id);
}


void WatchController::getViewingHistory(const HttpRequestPtr &, Callback &&cb, int id)
{
    auto db=app().getDbClient("default"); if(!db){cb(fail(k500InternalServerError,"Database unavailable"));return;} if(id<=0){cb(fail(k400BadRequest,"Invalid media id"));return;}
    db->execSqlAsync("SELECT id,media_id,watched_date FROM viewing_history WHERE media_id=? UNION SELECT 0,media_id,date(start_time,'localtime') FROM watch_session WHERE media_id=? AND end_time IS NOT NULL GROUP BY media_id,date(start_time,'localtime') ORDER BY watched_date DESC",[cb](const orm::Result &rows){Json::Value a(Json::arrayValue);for(const auto&r:rows){Json::Value v;v["id"]=r["id"].as<int>();v["mediaId"]=r["media_id"].as<int>();v["watchedDate"]=r["watched_date"].as<std::string>();a.append(v);}cb(HttpResponse::newHttpJsonResponse(a));},[cb](const orm::DrogonDbException &){cb(fail(k500InternalServerError,"Unable to get viewing history"));},id,id);
}

void WatchController::addViewingHistory(const HttpRequestPtr &req, Callback &&cb, int id)
{
    auto j=req->getJsonObject(); if(id<=0||!j||!j->isMember("watchedDate")||!(*j)["watchedDate"].isString()||(*j)["watchedDate"].asString().size()!=10){cb(fail(k400BadRequest,"watchedDate must be YYYY-MM-DD"));return;} auto db=app().getDbClient("default"); if(!db){cb(fail(k500InternalServerError,"Database unavailable"));return;}
    db->execSqlAsync("INSERT OR IGNORE INTO viewing_history(media_id,watched_date) SELECT ?,? WHERE EXISTS(SELECT 1 FROM media WHERE id=?)",[cb](const orm::Result&r){if(!r.affectedRows()){cb(fail(k409Conflict,"Date already exists or media not found"));return;}Json::Value v;v["id"]=static_cast<Json::Int64>(r.insertId());cb(HttpResponse::newHttpJsonResponse(v));},[cb](const orm::DrogonDbException &){cb(fail(k500InternalServerError,"Unable to add viewing date"));},id,(*j)["watchedDate"].asString(),id);
}

void WatchController::updateViewingHistory(const HttpRequestPtr &req, Callback &&cb, int id, int historyId)
{
    auto j=req->getJsonObject();if(id<=0||historyId<=0||!j||!j->isMember("watchedDate")||!(*j)["watchedDate"].isString()||(*j)["watchedDate"].asString().size()!=10){cb(fail(k400BadRequest,"watchedDate must be YYYY-MM-DD"));return;}auto db=app().getDbClient("default"); if(!db){cb(fail(k500InternalServerError,"Database unavailable"));return;}db->execSqlAsync("UPDATE viewing_history SET watched_date=?,updated_at=CURRENT_TIMESTAMP WHERE id=? AND media_id=?",[cb](const orm::Result&r){if(!r.affectedRows())cb(fail(k404NotFound,"Viewing date not found"));else cb(HttpResponse::newHttpJsonResponse(Json::Value("updated")));},[cb](const orm::DrogonDbException &){cb(fail(k409Conflict,"Unable to update viewing date"));},(*j)["watchedDate"].asString(),historyId,id);
}

void WatchController::deleteViewingHistory(const HttpRequestPtr &, Callback &&cb, int id, int historyId)
{
    auto db=app().getDbClient("default");if(id<=0||historyId<=0){cb(fail(k400BadRequest,"Invalid history id"));return;}db->execSqlAsync("DELETE FROM viewing_history WHERE id=? AND media_id=?",[cb](const orm::Result&r){if(!r.affectedRows())cb(fail(k404NotFound,"Viewing date not found"));else cb(HttpResponse::newHttpJsonResponse(Json::Value("deleted")));},[cb](const orm::DrogonDbException &){cb(fail(k500InternalServerError,"Unable to delete viewing date"));},historyId,id);
}


void WatchController::updateSessionRecord(const HttpRequestPtr &req, Callback &&cb, int id)
{
    auto j=req->getJsonObject(); if(id<=0||!j){cb(fail(k400BadRequest,"Invalid session or JSON body"));return;}
    auto db=app().getDbClient("default"); if(!db){cb(fail(k500InternalServerError,"Database unavailable"));return;}
    std::string date=j->get("watchedDate", "").asString(); std::string start=j->get("startTime", "").asString(); std::string end=j->get("endTime", "").asString();
    if(date.empty()||start.empty()){cb(fail(k400BadRequest,"watchedDate and startTime are required"));return;}
    std::string startValue=date+" "+start; std::string endValue=end.empty()?"":date+" "+end;
    const std::string source = j->get("timeSource", "manual").asString();
    if (source != "actual" && source != "manual" && source != "estimated") { cb(fail(k400BadRequest, "Invalid time source")); return; }
    const int requestedDuration = j->get("duration", 0).asInt();
    if (source == "manual" && requestedDuration < 0) { cb(fail(k400BadRequest, "duration must be non-negative")); return; }
    db->execSqlAsync("UPDATE watch_session SET start_time=?,end_time=NULLIF(?,''),duration=CASE WHEN ?='estimated' THEN (SELECT COALESCE(total_episodes,0)*COALESCE(episode_duration,0) FROM media WHERE id=?) ELSE NULLIF(?,0) END,time_source=?,episode_from=NULLIF(?,0),episode_to=NULLIF(?,0),remark=? WHERE id=? AND media_id=?",
        [cb](const orm::Result&r){if(!r.affectedRows())cb(fail(k404NotFound,"Session not found"));else cb(HttpResponse::newHttpJsonResponse(Json::Value("updated")));},
        [cb](const orm::DrogonDbException &){cb(fail(k400BadRequest,"Unable to update session record"));},
        startValue,endValue,source,j->get("mediaId",0).asInt(),requestedDuration,source,j->get("episodeFrom",0).asInt(),j->get("episodeTo",0).asInt(),j->get("remark","").asString(),id,j->get("mediaId",0).asInt());
}

void WatchController::getMediaLastEpisode(const HttpRequestPtr &, Callback &&cb, int id)
{
    if (id <= 0) { cb(fail(k400BadRequest, "Invalid media id")); return; }
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync(
        "SELECT MAX(COALESCE(episode_to,episode_from,0)) ep "
        "FROM watch_session WHERE media_id=?",
        [cb](const orm::Result &r) {
            Json::Value v;
            int ep = r[0]["ep"].as<int>();
            v["episode"] = ep > 0 ? ep : Json::Value(Json::nullValue);
            cb(HttpResponse::newHttpJsonResponse(v));
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get last episode")); },
        id);
}

// ═══════════════════════════════════════════════════
// 统计
// ═══════════════════════════════════════════════════

void WatchController::getTodayStatistics(const HttpRequestPtr &, Callback &&cb)
{
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync(
        "SELECT COALESCE(SUM(duration),0) duration,COUNT(*) count "
        "FROM watch_session WHERE date(start_time,'localtime')=date('now','localtime') AND end_time IS NOT NULL",
        [cb](const orm::Result &r) {
            Json::Value v; v["duration"] = r[0]["duration"].as<int>(); v["count"] = r[0]["count"].as<int>();
            cb(HttpResponse::newHttpJsonResponse(v));
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get statistics")); });
}

void WatchController::getMediaStatistics(const HttpRequestPtr &, Callback &&cb)
{
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync(
        "SELECT m.id,m.title,m.type,m.cover,m.status,m.total_episodes,m.episode_duration,m.updated_at,m.notes,"
        "COALESCE(SUM(CASE WHEN ws.end_time IS NOT NULL THEN ws.duration ELSE 0 END),0) total_duration,"
        "COALESCE(MAX(CASE WHEN ws.end_time IS NOT NULL "
        "  THEN MAX(COALESCE(ws.episode_to,0),COALESCE(ws.episode_from,0)) ELSE 0 END),0) watched_episodes,"
        "MIN(ws.start_time) first_watched_at,MAX(ws.end_time) last_watched_at "
        "FROM media m LEFT JOIN watch_session ws ON ws.media_id=m.id "
        "GROUP BY m.id ORDER BY "
        "CASE WHEN m.status='completed' THEN 0 ELSE 1 END,"
        "last_watched_at DESC,m.updated_at DESC,m.id DESC",
        [cb](const orm::Result &rows) {
            Json::Value arr(Json::arrayValue);
            for (const auto &r : rows) {
                Json::Value v;
                v["id"]             = r["id"].as<int>();
                v["title"]          = r["title"].as<std::string>();
                v["type"]           = r["type"].as<std::string>();
                v["cover"]          = r["cover"].as<std::string>();
                v["status"]         = r["status"].as<std::string>();
                v["totalEpisodes"]  = r["total_episodes"].isNull() ? Json::Value(Json::nullValue)
                                                                     : Json::Value(r["total_episodes"].as<int>());
                int td = r["total_duration"].as<int>();
                int we = r["watched_episodes"].as<int>();
                std::string st = r["status"].as<std::string>();

                v["totalDuration"]  = td;
                v["watchedEpisodes"]= we;
                int te = r["total_episodes"].isNull() ? 0 : r["total_episodes"].as<int>();
                v["progressPercent"] = te > 0 ? (std::min)(100, we * 100 / te) : 0;
                v["firstWatchedAt"] = r["first_watched_at"].isNull()
                    ? (st == "completed" ? Json::Value(r["updated_at"].as<std::string>())
                                          : Json::Value(Json::nullValue))
                    : Json::Value(r["first_watched_at"].as<std::string>());
                v["lastWatchedAt"]  = r["last_watched_at"].isNull()
                    ? (st == "completed" ? Json::Value(r["updated_at"].as<std::string>())
                                          : Json::Value(Json::nullValue))
                    : Json::Value(r["last_watched_at"].as<std::string>());
                v["notes"] = r["notes"].as<std::string>();
                arr.append(v);
            }
            cb(HttpResponse::newHttpJsonResponse(arr));
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get media statistics")); });
}


void WatchController::getDashboard(const HttpRequestPtr &, Callback &&cb)
{
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync(
        "SELECT "
        "COALESCE(SUM(CASE WHEN date(start_time,\'localtime\')=date(\'now\',\'localtime\') THEN duration ELSE 0 END),0) td,"
        "COALESCE(SUM(CASE WHEN strftime(\'%Y-%m\',start_time,\'localtime\')=strftime(\'%Y-%m\',\'now\',\'localtime\') THEN duration ELSE 0 END),0) mo,"
        "(SELECT COUNT(DISTINCT date(start_time,\'localtime\')) FROM watch_session WHERE end_time IS NOT NULL) tld "
        "FROM watch_session WHERE end_time IS NOT NULL",
        [cb, db](const orm::Result &s) {
            db->execSqlAsync(
                "SELECT m.id mid,m.title,m.cover,ws.end_time lw "
                "FROM watch_session ws JOIN media m ON m.id=ws.media_id "
                "WHERE ws.end_time IS NOT NULL ORDER BY ws.end_time DESC LIMIT 1",
                [cb, s, db](const orm::Result &recent) {
                    // All surfaces use the same fact-based total: completed watch sessions only.
                    db->execSqlAsync(
                        "SELECT COALESCE(SUM(duration),0) tot FROM watch_session WHERE end_time IS NOT NULL",
                        [cb, s, recent](const orm::Result &t) {
                            Json::Value body;
                            body["todayMinutes"]  = s[0]["td"].as<int>();
                            body["monthMinutes"]  = s[0]["mo"].as<int>();
                            body["totalDays"]    = s[0]["tld"].as<int>();
                            body["totalMinutes"] = t[0]["tot"].as<int>();
                            body["recentWatch"]   = Json::nullValue;
                            if (!recent.empty()) {
                                Json::Value w;
                                w["mediaId"]       = recent[0]["mid"].as<int>();
                                w["title"]         = recent[0]["title"].as<std::string>();
                                w["cover"]         = recent[0]["cover"].as<std::string>();
                                w["lastWatchedAt"] = recent[0]["lw"].as<std::string>();
                                body["recentWatch"]= w;
                            }
                            cb(HttpResponse::newHttpJsonResponse(body));
                        },
                        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get total")); });
                },
                [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get recent")); });
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get dashboard")); });
}
void WatchController::getYearStatistics(const HttpRequestPtr &, Callback &&cb)
{
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync(
        "SELECT strftime('%Y-%m',start_time,'localtime') month,"
        "COALESCE(SUM(duration),0) total_minutes,COUNT(*) sessions "
        "FROM watch_session WHERE end_time IS NOT NULL "
        "AND strftime('%Y',start_time,'localtime')=strftime('%Y','now','localtime') "
        "GROUP BY month ORDER BY month",
        [cb](const orm::Result &rows) {
            Json::Value data(Json::arrayValue);
            int total = 0, totalSessions = 0, bestMonth = 0;
            std::string bestLabel;
            for (const auto &r : rows) {
                Json::Value v;
                v["month"] = r["month"].as<std::string>();
                v["minutes"] = r["total_minutes"].as<int>();
                v["sessions"] = r["sessions"].as<int>();
                total += v["minutes"].as<int>();
                totalSessions += v["sessions"].as<int>();
                if (v["minutes"].as<int>() > bestMonth) {
                    bestMonth = v["minutes"].as<int>();
                    bestLabel = v["month"].as<std::string>();
                }
                data.append(v);
            }
            Json::Value body;
            body["year"] = rows.empty() ? "" : rows[0]["month"].as<std::string>().substr(0, 4);
            body["totalMinutes"] = total;
            body["totalHours"] = total / 60;
            body["totalSessions"] = totalSessions;
            body["bestMonth"] = bestLabel;
            body["bestMonthMinutes"] = bestMonth;
            body["months"] = data;
            cb(HttpResponse::newHttpJsonResponse(body));
        },
        [cb](const orm::DrogonDbException &) {
            cb(fail(k500InternalServerError, "Unable to get year statistics"));
        });
}

void WatchController::getRangeStatistics(const HttpRequestPtr &req, Callback &&cb)
{
    auto from=req->getParameter("from"), to=req->getParameter("to");
    if(from.empty()||to.empty()){cb(fail(k400BadRequest,"from and to are required"));return;}
    auto db=app().getDbClient("default");
    db->execSqlAsync("SELECT COALESCE(SUM(duration),0) minutes, COUNT(*) sessions FROM watch_session WHERE end_time IS NOT NULL AND date(start_time,'localtime') BETWEEN date(?) AND date(?)",[cb,from,to](const orm::Result&r){Json::Value v;v["from"]=from;v["to"]=to;v["minutes"]=r[0]["minutes"].as<int>();v["sessions"]=r[0]["sessions"].as<int>();cb(HttpResponse::newHttpJsonResponse(v));},[cb](const orm::DrogonDbException &){cb(fail(k500InternalServerError,"Unable to get range statistics"));},from,to);
}

void WatchController::getPeriodStatistics(const HttpRequestPtr &, Callback &&cb)
{
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }
    db->execSqlAsync(
        "SELECT "
        "COALESCE(SUM(CASE WHEN date(start_time,'localtime') >= date('now','localtime','-6 days') THEN duration ELSE 0 END),0) week_minutes,"
        "COALESCE(SUM(CASE WHEN strftime('%Y-%m',start_time,'localtime') = strftime('%Y-%m','now','localtime') THEN duration ELSE 0 END),0) month_minutes,"
        "COALESCE(SUM(CASE WHEN strftime('%Y',start_time,'localtime') = strftime('%Y','now','localtime') THEN duration ELSE 0 END),0) year_minutes,"
        "COALESCE(SUM(duration),0) total_minutes,"
        "COUNT(CASE WHEN date(start_time,'localtime') >= date('now','localtime','-6 days') THEN 1 END) week_sessions,"
        "COUNT(CASE WHEN strftime('%Y-%m',start_time,'localtime') = strftime('%Y-%m','now','localtime') THEN 1 END) month_sessions,"
        "COUNT(CASE WHEN strftime('%Y',start_time,'localtime') = strftime('%Y','now','localtime') THEN 1 END) year_sessions,"
        "COUNT(*) total_sessions FROM watch_session WHERE end_time IS NOT NULL",
        [cb](const orm::Result &rows) {
            Json::Value body;
            const auto &r = rows[0];
            body["weekMinutes"] = r["week_minutes"].as<int>(); body["monthMinutes"] = r["month_minutes"].as<int>();
            body["yearMinutes"] = r["year_minutes"].as<int>(); body["totalMinutes"] = r["total_minutes"].as<int>();
            body["weekSessions"] = r["week_sessions"].as<int>(); body["monthSessions"] = r["month_sessions"].as<int>();
            body["yearSessions"] = r["year_sessions"].as<int>(); body["totalSessions"] = r["total_sessions"].as<int>();
            cb(HttpResponse::newHttpJsonResponse(body));
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get period statistics")); });
}

// /api/random-memory 在 getRandomMemory 中实现


void WatchController::getAppStatus(const HttpRequestPtr &, Callback &&cb)
{
    Json::Value v;
    v["name"] = "WatchTime";
    v["mode"] = "personal-desktop";
    v["version"] = "0.1.0";
    v["running"] = true;
    v["host"] = "127.0.0.1";
    v["port"] = 5555;
    cb(HttpResponse::newHttpJsonResponse(v));
}

void WatchController::shutdownApp(const HttpRequestPtr &, Callback &&cb)
{
    Json::Value v;
    v["accepted"] = true;
    cb(HttpResponse::newHttpJsonResponse(v));
    app().getLoop()->queueInLoop([] { app().quit(); });
}
