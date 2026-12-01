#!/usr/bin/env python3
"""修复 WatchController.cc 中 getDashboard 函数的 SQL 和回调结构"""

import re

path = "/home/ice/projects/WatchTime/controllers/WatchController.cc"
with open(path) as f:
    content = f.read()

# 旧的 getDashboard 完整 SQL（从第一个 execSqlAsync 到对应的分号）
old_sql = '''    db->execSqlAsync(
        "SELECT "
        "COALESCE(SUM(CASE WHEN date(start_time,'localtime')=date('now','localtime') THEN duration ELSE 0 END),0) td,"
        "COALESCE(SUM(CASE WHEN date(start_time,'localtime')>=date('now','localtime','-6 days') THEN duration ELSE 0 END),0) wk,"
        "COALESCE(SUM(CASE WHEN strftime('%Y-%m',start_time,'localtime')=strftime('%Y-%m','now','localtime') THEN duration ELSE 0 END),0) mo,"
        "(SELECT COUNT(DISTINCT date(start_time,'localtime')) FROM watch_session WHERE end_time IS NOT NULL) tld "
        "FROM watch_session WHERE end_time IS NOT NULL",
        "FROM watch_session WHERE end_time IS NOT NULL",
        db->execSqlAsync(
            "SELECT m.id mid,m.title,m.cover,ws.end_time lw "
            "FROM watch_session ws JOIN media m ON m.id=ws.media_id "
            "WHERE ws.end_time IS NOT NULL ORDER BY ws.end_time DESC LIMIT 1",
            [cb, s](const orm::Result &recent) {
                Json::Value body;
                body["todayMinutes"]  = s[0]["td"].as<int>();
                body["weekMinutes"]   = s[0]["wk"].as<int>();
                body["monthMinutes"]  = s[0]["mo"].as<int>();
                body["totalDays"] = s[0]["st"].as<int>();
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
            [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get recent")); });'''

new_sql = '''    db->execSqlAsync(
        "SELECT "
        "COALESCE(SUM(CASE WHEN date(start_time,'localtime')=date('now','localtime') THEN duration ELSE 0 END),0) td,"
        "COALESCE(SUM(CASE WHEN date(start_time,'localtime')>=date('now','localtime','-6 days') THEN duration ELSE 0 END),0) wk,"
        "COALESCE(SUM(CASE WHEN strftime('%Y-%m',start_time,'localtime')=strftime('%Y-%m','now','localtime') THEN duration ELSE 0 END),0) mo,"
        "(SELECT COUNT(DISTINCT date(start_time,'localtime')) FROM watch_session WHERE end_time IS NOT NULL) tld "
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
                    body["totalDays"] = s[0]["tld"].as<int>();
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
        [cb](const orm::DrogonDbException &) { cb(fail(k500InternalServerError, "Unable to get dashboard")); });'''

if old_sql in content:
    content = content.replace(old_sql, new_sql)
    with open(path, 'w') as f:
        f.write(content)
    print("✅ getDashboard 函数修复完成")
else:
    print("❌ 未找到匹配的旧 SQL，可能需要手动修复")
    print("以下为实际内容中的前 200 字符：")
    idx = content.find("db->execSqlAsync(")
    if idx >= 0:
        print(content[idx:idx+800])
