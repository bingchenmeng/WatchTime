#pragma once
#include <drogon/HttpController.h>

using namespace drogon;

class WatchController : public HttpController<WatchController>
{
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(WatchController::listMedia, "/api/media", Get);
    ADD_METHOD_TO(WatchController::getMedia, "/api/media/{1}", Get);
    ADD_METHOD_TO(WatchController::createMedia, "/api/media", Post);
    ADD_METHOD_TO(WatchController::updateMedia, "/api/media/{1}", Put);
    ADD_METHOD_TO(WatchController::deleteMedia, "/api/media/{1}", Delete);
    ADD_METHOD_TO(WatchController::startWatching, "/api/watch/start", Post);
    ADD_METHOD_TO(WatchController::endWatching, "/api/watch/end", Post);
    ADD_METHOD_TO(WatchController::getActiveWatching, "/api/watch/active", Get);
    ADD_METHOD_TO(WatchController::getHistory, "/api/watch/history", Get);
    ADD_METHOD_TO(WatchController::getMediaSessions, "/api/media/{1}/sessions", Get);
    ADD_METHOD_TO(WatchController::getViewingHistory, "/api/media/{1}/history", Get);
    ADD_METHOD_TO(WatchController::addViewingHistory, "/api/media/{1}/history", Post);
    ADD_METHOD_TO(WatchController::updateViewingHistory, "/api/media/{1}/history/{2}", Put);
    ADD_METHOD_TO(WatchController::deleteViewingHistory, "/api/media/{1}/history/{2}", Delete);
    ADD_METHOD_TO(WatchController::updateSessionRecord, "/api/watch/session/{1}", Put);
    ADD_METHOD_TO(WatchController::getMediaLastEpisode, "/api/media/{1}/last-episode", Get);
    ADD_METHOD_TO(WatchController::getTodayStatistics, "/api/statistics/today", Get);
    ADD_METHOD_TO(WatchController::getMediaStatistics, "/api/statistics/media", Get);
    ADD_METHOD_TO(WatchController::getDashboard, "/api/dashboard", Get);
    ADD_METHOD_TO(WatchController::autoFillMedia, "/api/media/auto-fill", Get);
    ADD_METHOD_TO(WatchController::getRandomMemory, "/api/random-memory", Get);
    ADD_METHOD_TO(WatchController::getYearStatistics, "/api/statistics/year", Get);
    ADD_METHOD_TO(WatchController::getAppStatus, "/api/app/status", Get);
    ADD_METHOD_TO(WatchController::shutdownApp, "/api/app/shutdown", Post);
    ADD_METHOD_TO(WatchController::getPeriodStatistics, "/api/statistics/periods", Get);
    ADD_METHOD_TO(WatchController::getRangeStatistics, "/api/statistics/range", Get);
    METHOD_LIST_END

    void listMedia(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void getMedia(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&, int id);
    void createMedia(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void updateMedia(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&, int id);
    void deleteMedia(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&, int id);
    void startWatching(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void endWatching(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void getActiveWatching(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void getHistory(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void getMediaSessions(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&, int id);
    void getViewingHistory(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&, int id);
    void addViewingHistory(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&, int id);
    void updateViewingHistory(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&, int id, int historyId);
    void deleteViewingHistory(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&, int id, int historyId);
    void updateSessionRecord(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&, int id);
    void getMediaLastEpisode(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&, int id);
    void getTodayStatistics(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void getMediaStatistics(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void getDashboard(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void getPeriodStatistics(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void getRangeStatistics(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void autoFillMedia(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void getRandomMemory(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void getYearStatistics(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void getAppStatus(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
    void shutdownApp(const HttpRequestPtr &, std::function<void(const HttpResponsePtr &)> &&);
};
