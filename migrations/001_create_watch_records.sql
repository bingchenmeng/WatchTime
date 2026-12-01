-- 为观看历史查询建立组合索引，避免用户数据增长后全表扫描。
CREATE INDEX IF NOT EXISTS idx_watch_records_user_watch_time
ON watch_records (user_id, watch_time DESC);