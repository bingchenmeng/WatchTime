#!/bin/bash
# 修复 Dashboard.vue - 删除进度条、改连续为累计

FILE="/home/ice/projects/WatchTime/frontend/src/Dashboard.vue"

# 1. 删除 todayProgress 计算属性行
sed -i "/^const todayProgress = computed/d" "$FILE"

# 2. 删除进度条 div 和 "按 2 小时" 行
sed -i '/<div class="dashboard-progress"/,/aria-label="今天观看进度">/d' "$FILE"
sed -i '/<span :style/,/<\/span>/d' "$FILE"
sed -i '/<small>按 2 小时日目标计算<\/small>/d' "$FILE"

# 3. 连续→累计  currentStreak→totalDays
sed -i 's/连续记录/累计记录/g' "$FILE"
sed -i 's/currentStreak/totalDays/g' "$FILE"

echo "Dashboard.vue 修复完成"

# ============================================
# 修复后端 - 把递归 CTE streak 改成累计天数
FILE2="/home/ice/projects/WatchTime/controllers/WatchController.cc"

# 替换 SQL: 用 COUNT DISTINCT 替代递归 CTE 的 current_streak
# 先找到 getDashboard 函数的范围，再替换
sed -i '/WITH RECURSIVE/,/streak(day) AS/{
/WITH RECURSIVE/r /dev/stdin
d
}' "$FILE2" << 'SQLEOF'
SELECT COUNT(DISTINCT date(start_time,'localtime')) FROM watch_session WHERE end_time IS NOT NULL) total_days
SQLEOF

# 替换 current_streak 为 total_days（在 JSON body 中）
sed -i 's/currentStreak/totalDays/g' "$FILE2"

echo "WatchController.cc 修复完成"

# ============================================
# 构建
cd /home/ice/projects/WatchTime/build 2>/dev/null && make -j$(nproc) 2>&1 | tail -5
echo "构建完成"
