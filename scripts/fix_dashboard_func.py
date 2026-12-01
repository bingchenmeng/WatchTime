#!/usr/bin/env python3
"""暴力替换 getDashboard 的整个函数体"""
import os

path = "/home/ice/projects/WatchTime/controllers/WatchController.cc"
with open(path, 'r') as f:
    content = f.read()

# 新 getDashboard 实现
new_func = '''
void WatchController::getDashboard(const HttpRequestPtr &, Callback &&cb)
{
    auto db = app().getDbClient("default");
    if (!db) { cb(fail(k500InternalServerError, "Database unavailable")); return; }

    db->execSqlAsync(
        "SELECT "
        "COALESCE(SUM(CASE WHEN date(start_time,\\'localtime\\')=date(\\'now\\',\\'localtime\\') THEN duration ELSE 0 END),0) td,"
        "COALESCE(SUM(CASE WHEN date(start_time,\\'localtime\\')>=date(\\'now\\',\\'localtime\\',\\'-6 days\\') THEN duration ELSE 0 END),0) wk,"
        "COALESCE(SUM(CASE WHEN strftime(\\'%Y-%m\\',start_time,\\'localtime\\')=strftime(\\'%Y-%m\\',\\'now\\',\\'localtime\\') THEN duration ELSE 0 END),0) mo,"
        "(SELECT COUNT(DISTINCT date(start_time,\\'localtime\\')) FROM watch_session WHERE end_time IS NOT NULL) tld "
        "FROM watch_session WHERE end_time IS NOT NULL",
        [cb, db](const orm::Result &s) {
            db->execSqlAsync(
                "SELECT m.id mid,m.title,m.cover,ws.end_time lw "
                "FROM watch_session ws JOIN media m ON m.id=ws.media_id "
                "WHERE ws.end_time IS NOT NULL ORDER BY ws.end_time DESC LIMIT 1",
                [cb, s](const orm::Result &recent) {
                    Json::Value body;
                    body["todayMinutes"]  = s[0]["td"].as<int>();
                    body["weekMinutes"]   = s[0]["wk"].as<int>();
                    body["monthMinutes"]  = s[0]["mo"].as<int>();
                    body["totalDays"]    = s[0]["tld"].as<int>();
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
                [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get recent")); });
        },
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get dashboard")); });
}
'''

# 找到函数边界
start_marker = "void WatchController::getDashboard(const HttpRequestPtr &, Callback &&cb)"
end_marker = "void WatchController::getYearStatistics"

start_idx = content.find(start_marker)
end_idx = content.find(end_marker)

if start_idx == -1 or end_idx == -1:
    print("ERROR: 找不到函数边界")
    print(f"start_marker found: {start_idx != -1}")
    print(f"end_marker found: {end_idx != -1}")
    exit(1)

# 从 start_marker 所在行开始替换到 end_marker 所在行的前一行
content_before = content[:start_idx]
content_after = content[end_idx:]

new_content = content_before + new_func + content_after

with open(path, 'w') as f:
    f.write(new_content)

print("替换完成!")
