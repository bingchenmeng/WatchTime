#!/bin/bash
# WatchTime API 冒烟测试
# 用法: ./scripts/test_api.sh [host]
# 需要后端已启动

HOST="${1:-http://localhost:5555}"
PASS=0
FAIL=0

pass() { PASS=$((PASS+1)); echo "  ✅ $1"; }
fail() { FAIL=$((FAIL+1)); echo "  ❌ $1 — $2"; }

check() {
  local desc="$1" expect="$2" url="$3" method="${4:-GET}" body="$5"
  local resp
  if [ "$method" = "GET" ]; then
    resp=$(curl -s -w "\n%{http_code}" "$HOST$url" 2>/dev/null)
  else
    resp=$(curl -s -w "\n%{http_code}" -X "$method" -H "Content-Type: application/json" -d "$body" "$HOST$url" 2>/dev/null)
  fi
  local code=$(echo "$resp" | tail -1)
  local data=$(echo "$resp" | sed '$d')
  if [ "$code" = "$expect" ]; then pass "$desc"; else fail "$desc" "期望 $expect, 得到 $code"; fi
}

echo "═══ WatchTime API 冒烟测试 ═══"
echo ""

# 1. 媒体库
check "列出媒体" 200 "/api/media"
check "搜索媒体" 200 "/api/media?search=巨人"
check "查询不存在媒体" 404 "/api/media/99999"
check "创建媒体" 200 "/api/media" POST '{"title":"测试用剧","type":"日漫"}'
check "创建媒体缺标题" 400 "/api/media" POST '{"type":"日漫"}'
check "创建媒体无效status" 400 "/api/media" POST '{"title":"测试","status":"invalid"}'

# 2. 观看会话 (需要先有 mediaId)
MEDIA_ID=$(curl -s "$HOST/api/media" | python3 -c "import json,sys; data=json.load(sys.stdin); print([m['id'] for m in data if '测试用剧' in m['title']][0])" 2>/dev/null)
if [ -n "$MEDIA_ID" ] && [ "$MEDIA_ID" != "0" ]; then
  check "开始观看" 200 "/api/watch/start" POST "{\"mediaId\":$MEDIA_ID}"

  # 获取活跃会话 ID
  SESSION_ID=$(curl -s "$HOST/api/watch/active" | python3 -c "import json,sys; d=json.load(sys.stdin); print(d.get('id',0))" 2>/dev/null)
  check "获取活跃会话" 200 "/api/watch/active"

  check "重复开始返回冲突" 409 "/api/watch/start" POST "{\"mediaId\":$MEDIA_ID}"

  if [ -n "$SESSION_ID" ] && [ "$SESSION_ID" != "0" ]; then
    check "结束观看" 200 "/api/watch/end" POST "{\"sessionId\":$SESSION_ID,\"remark\":\"测试\"}"
    check "重复结束返回404" 404 "/api/watch/end" POST "{\"sessionId\":$SESSION_ID}"
  fi

  # 清理测试数据
  curl -s -X DELETE "$HOST/api/media/$MEDIA_ID" -o /dev/null
fi

# 3. 统计
check "今日统计" 200 "/api/statistics/today"
check "媒体统计" 200 "/api/statistics/media"
check "仪表板" 200 "/api/dashboard"
check "观看历史" 200 "/api/watch/history"

echo ""
echo "═══ 结果: $PASS 通过, $FAIL 失败 ═══"
[ "$FAIL" -eq 0 ] && echo "🎉 全部通过！" || echo "💥 有 $FAIL 个测试失败"
exit $FAIL
