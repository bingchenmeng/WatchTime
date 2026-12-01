#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
"$ROOT/start-watchtime.sh" &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
for _ in $(seq 1 50); do
  if curl -fsS http://127.0.0.1:${WATCHTIME_PORT:-5555}/api/app/status >/dev/null 2>&1; then break; fi
  sleep 0.2
done
xdg-open "http://127.0.0.1:${WATCHTIME_PORT:-5555}/" >/dev/null 2>&1 || true
wait "$pid"
