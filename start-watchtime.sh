#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DATA_DIR="${WATCHTIME_DATA_DIR:-${XDG_DATA_HOME:-$HOME/.local/share}/watchtime}"
DB_PATH="${WATCHTIME_DB_PATH:-$DATA_DIR/watch_time.db}"
PORT="${WATCHTIME_PORT:-5555}"
CONFIG="$DATA_DIR/config.json"

mkdir -p "$DATA_DIR/uploads"

# Keep the repository configuration as a template, but make runtime data user-owned.
# The project config is JSON-with-comments, so use targeted replacements instead of parsing it.
sed -e "s#\"filename\": \"watch_time.db\"#\"filename\": \"$DB_PATH\"#" \
    -e "s#\"port\": 5555#\"port\": $PORT#" \
    -e 's#"address": "0.0.0.0"#"address": "127.0.0.1"#' \
    -e "s#\"document_root\": \"frontend/dist\"#\"document_root\": \"$ROOT/frontend/dist\"#" \
    "$ROOT/config.json" > "$CONFIG"

if [[ ! -x "$ROOT/build/WatchTime" ]]; then
  echo "WatchTime 后端尚未构建，正在构建…"
  cmake -S "$ROOT" -B "$ROOT/build"
  cmake --build "$ROOT/build" -j"$(nproc)"
fi

export WATCHTIME_CONFIG_PATH="$CONFIG"
cd "$ROOT"
echo "WatchTime 本地版已启动：http://127.0.0.1:$PORT"
echo "数据目录：$DATA_DIR"
exec "$ROOT/build/WatchTime"
