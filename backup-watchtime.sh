#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DATA_DIR="${WATCHTIME_DATA_DIR:-${XDG_DATA_HOME:-$HOME/.local/share}/watchtime}"
DB="$DATA_DIR/watch_time.db"
OUT="${1:-$HOME/WatchTime-backups}"
mkdir -p "$OUT"
[ -f "$DB" ] || { echo "未找到数据库：$DB" >&2; exit 1; }
stamp=$(date +%Y%m%d-%H%M%S)
file="$OUT/watch_time-$stamp.db"
sqlite3 "$DB" ".backup '$file'"
echo "备份已创建：$file"
