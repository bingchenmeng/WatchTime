-- 媒体库元数据与观看历史分离：媒体条目不等于一次观看行为。
CREATE TABLE IF NOT EXISTS media_items (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    title TEXT NOT NULL,
    media_type TEXT NOT NULL,
    region TEXT NOT NULL DEFAULT '',
    status TEXT NOT NULL DEFAULT 'want_to_watch',
    release_date TEXT,
    note TEXT NOT NULL DEFAULT '',
    create_time DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    update_time DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE (title, media_type)
);

CREATE INDEX IF NOT EXISTS idx_media_items_type_status
ON media_items (media_type, status);