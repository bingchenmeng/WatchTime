#!/usr/bin/env bash
set -euo pipefail
DATA_DIR="${WATCHTIME_DATA_DIR:-${XDG_DATA_HOME:-$HOME/.local/share}/watchtime}"
DB="$DATA_DIR/watch_time.db"
SRC="${1:-}"
[ -n "$SRC" ] && [ -f "$SRC" ] || { echo "用法：$0 /path/to/backup.db" >&2; exit 1; }
mkdir -p "$DATA_DIR"
if [ -f "$DB" ]; then
  stamp=$(date +%Y%m%d-%H%M%S)
  cp -a "$DB" "$DB.before-restore-$stamp"
fi
sqlite3 "$SRC" 'PRAGMA integrity_check;' | grep -qx ok || { echo "备份文件校验失败，未恢复" >&2; exit 1; }
sqlite3 "$SRC" ".backup '$DB'"
echo "恢复完成：$DB"
