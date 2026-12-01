PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS media (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    title TEXT NOT NULL,
    type TEXT NOT NULL DEFAULT 'Other',
    cover TEXT NOT NULL DEFAULT '',
    description TEXT NOT NULL DEFAULT '',
    notes TEXT NOT NULL DEFAULT '',
    memory_written_at DATETIME,
    rating INTEGER,
    total_episodes INTEGER,
    episode_duration INTEGER,
    status TEXT NOT NULL DEFAULT 'want_to_watch',
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS watch_session (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    media_id INTEGER NOT NULL,
    start_time DATETIME NOT NULL,
    end_time DATETIME,
    duration INTEGER,
    episode_from INTEGER,
    episode_to INTEGER,
    remark TEXT NOT NULL DEFAULT '',
    mood TEXT NOT NULL DEFAULT '',
    location TEXT NOT NULL DEFAULT '',
    companions TEXT NOT NULL DEFAULT '',
    tags TEXT NOT NULL DEFAULT '',
    favorite_character TEXT NOT NULL DEFAULT '',
    memorable_scene TEXT NOT NULL DEFAULT '',
    summary TEXT NOT NULL DEFAULT '',
    rating INTEGER,
    spoiler INTEGER NOT NULL DEFAULT 0,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (media_id) REFERENCES media(id) ON DELETE CASCADE
);

CREATE INDEX IF NOT EXISTS idx_media_updated_at ON media(updated_at DESC);
CREATE INDEX IF NOT EXISTS idx_session_media_start ON watch_session(media_id, start_time DESC);
CREATE INDEX IF NOT EXISTS idx_session_start ON watch_session(start_time DESC);

CREATE TABLE IF NOT EXISTS viewing_history (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    media_id INTEGER NOT NULL,
    watched_date TEXT NOT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE(media_id, watched_date),
    FOREIGN KEY (media_id) REFERENCES media(id) ON DELETE CASCADE
);
CREATE INDEX IF NOT EXISTS idx_history_media_date ON viewing_history(media_id, watched_date DESC);