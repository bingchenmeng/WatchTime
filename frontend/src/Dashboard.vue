<script setup>
import { apiFetch } from "./api"
import { computed, onMounted, ref } from 'vue'

const loading = ref(false)
const errorMessage = ref('')
const dashboard = ref({ todayMinutes: 0, monthMinutes: 0, totalDays: 0, totalMinutes: 0, recentWatch: null })
const periods = ref({ weekMinutes: 0, monthMinutes: 0, yearMinutes: 0, totalMinutes: 0, weekSessions: 0, monthSessions: 0, yearSessions: 0, totalSessions: 0 })
const yearReport = ref({ year: '', months: [] })
const range = ref({ from: '', to: '', minutes: 0, sessions: 0 })
const rangeLoading = ref(false)

// ── Type/Source breakdown ──
const typeBreakdown = ref([])
const sourceBreakdown = ref([])
const mediaStats = ref({ total: 0 })

async function loadBreakdown() {
  try {
    const [typeRes, mediaRes] = await Promise.all([
      apiFetch('/api/statistics/types'),
      apiFetch('/api/statistics/media'),
    ])
    const typeBody = await typeRes.json()
    if (typeRes.ok && Array.isArray(typeBody)) typeBreakdown.value = typeBody
    const mediaBody = await mediaRes.json()
    if (mediaRes.ok && Array.isArray(mediaBody)) {
      mediaStats.value = { total: mediaBody.length }
      // Source breakdown: count sessions by timeSource
      const sourceCounts = { actual: 0, manual: 0, estimated: 0 }
      for (const item of mediaBody) {
        if (item.status) sourceCounts[item.status === 'completed'] = (sourceCounts[item.status === 'completed'] || 0) + 1
      }
      // Try to get session-based source breakdown
      try {
        const histRes = await apiFetch('/api/watch/history?limit=500')
        const histBody = await histRes.json()
        if (histRes.ok && histBody.data) {
          const sc = { actual: 0, manual: 0, estimated: 0 }
          for (const r of histBody.data) {
            const src = r.timeSource || 'actual'
            if (sc[src] !== undefined) sc[src]++
          }
          sourceBreakdown.value = Object.entries(sc)
            .filter(([, count]) => count > 0)
            .map(([key, count]) => ({ source: key, count, label: { actual: '真实计时', manual: '手动填写', estimated: '估算' }[key] || key }))
            .sort((a, b) => b.count - a.count)
        }
      } catch {}
    }
  } catch {}
}


function formatDuration(minutes) {
    const value = Number(minutes) || 0
    const hours = Math.floor(value / 60)
    const rest = value % 60
    if (!hours) return `${rest} 分钟`
    if (!rest) return `${hours} 小时`
    return `${hours} 小时 ${rest} 分钟`
}

function formatDate(value) {
    if (!value) return '尚未记录'
    const date = new Date(value.replace(' ', 'T') + 'Z')
    if (Number.isNaN(date.getTime())) return value
    return date.toLocaleString('zh-CN', {
        month: 'long',
        day: 'numeric',
        hour: '2-digit',
        minute: '2-digit',
    })
}

async function loadDashboard() {
    loading.value = true
    errorMessage.value = ''
    try {
        const [dashboardResponse, periodsResponse, yearResponse] = await Promise.all([apiFetch('/api/dashboard'), apiFetch('/api/statistics/periods'), apiFetch('/api/statistics/year')])
        const body = await dashboardResponse.json()
        const periodBody = await periodsResponse.json()
        const yearBody = await yearResponse.json()
        if (!dashboardResponse.ok) throw new Error(body.message || '加载统计失败。')
        if (!periodsResponse.ok) throw new Error(periodBody.message || '加载统计失败。')
        if (!yearResponse.ok) throw new Error(yearBody.message || '加载年度统计失败。')
        dashboard.value = { ...dashboard.value, ...body }
        periods.value = { ...periods.value, ...periodBody }
        yearReport.value = yearBody
    } catch (error) { errorMessage.value = error.message } finally { loading.value = false }
}

async function loadRange() { if (!range.value.from || !range.value.to) return; rangeLoading.value = true; try { const r = await apiFetch(`/api/statistics/range?from=${range.value.from}&to=${range.value.to}`); const body = await r.json(); if (!r.ok) throw new Error(body.message || '范围统计失败'); range.value = { ...range.value, ...body } } catch (e) { errorMessage.value = e.message } finally { rangeLoading.value = false } }
async function loadAll() {
  await Promise.all([loadDashboard(), loadBreakdown()])
}
onMounted(loadAll)
</script>

<template>
    <main class="dashboard-page">
        <header class="dashboard-header">
            <div>
                <p class="eyebrow">COMPANIONSHIP / FACTS</p>
                <h1>那些被故事陪伴过的时间。</h1>
                <p class="dashboard-subtitle">看看你曾把多少时间交给了故事。</p>
            </div>
            <button class="secondary-button dashboard-refresh" :disabled="loading" @click="loadDashboard">
                {{ loading ? '整理中…' : '重新整理' }}
            </button>
        </header>

        <p v-if="errorMessage" class="message error">{{ errorMessage }}</p>

        <section class="dashboard-stat-grid" aria-label="观看统计">
            <article class="dashboard-stat-card"><span class="dashboard-stat-label">今天观看</span><strong>{{ formatDuration(dashboard.todayMinutes) }}</strong><small>今天实际记录的时间</small></article>
            <article class="dashboard-stat-card"><span class="dashboard-stat-label">本周观看</span><strong>{{ formatDuration(periods.weekMinutes) }}</strong><small>{{ periods.weekSessions }} 次记录</small></article>
            <article class="dashboard-stat-card"><span class="dashboard-stat-label">本月观看</span><strong>{{ formatDuration(periods.monthMinutes) }}</strong><small>{{ periods.monthSessions }} 次记录</small></article>
            <article class="dashboard-stat-card"><span class="dashboard-stat-label">本年观看</span><strong>{{ formatDuration(periods.yearMinutes) }}</strong><small>{{ periods.yearSessions }} 次记录</small></article>
        </section>

        <section class="dashboard-panel range-panel"><div class="dashboard-section-heading"><div><p class="eyebrow">YOUR RANGE</p><h2>选择一段时间</h2><p class="dashboard-panel-subtitle">只查看这段时间里真实记录的观看。</p></div></div><div class="range-controls"><label>从 <input v-model="range.from" type="date"></label><label>到 <input v-model="range.to" type="date"></label><button class="primary-button" :disabled="rangeLoading || !range.from || !range.to" @click="loadRange">{{ rangeLoading ? '整理中…' : '查看这段时间' }}</button></div><div v-if="range.from && range.to" class="range-result"><strong>{{ formatDuration(range.minutes) }}</strong><span>{{ range.from }} 至 {{ range.to }} · {{ range.sessions }} 次真实记录</span></div></section>

        <section class="dashboard-panel year-panel">
            <div class="dashboard-section-heading"><div><p class="eyebrow">A YEAR OF STORIES</p><h2>{{ yearReport.year || '今年' }}的观看节奏</h2></div><span class="dashboard-section-index">12 MONTHS</span></div>
            <div v-if="yearReport.months.length" class="month-chart"><div v-for="month in yearReport.months" :key="month.month" class="month-column"><div class="month-track"><div class="month-bar" :style="{ height: `${Math.max((month.minutes / Math.max(...yearReport.months.map(item => item.minutes), 1)) * 100, month.minutes ? 8 : 2)}%` }"></div></div><span>{{ Number(month.month.slice(5, 7)) }}月</span></div></div>
            <div v-else class="dashboard-empty"><span class="dashboard-empty-icon">🌱</span><strong>今年还没有观看记录</strong><span>记录一部作品，属于你的年度图表会慢慢长出来。</span></div>
        </section>

        <!-- 统计页只保留观看事实与趋势，不混入作品或回忆内容 -->
        <section class="dashboard-lower-grid">
            <!-- ── Type Breakdown ── -->
            <article class="dashboard-panel">
                <div class="dashboard-section-heading">
                    <div>
                        <p class="eyebrow">TYPE BREAKDOWN</p>
                        <h2>作品类型分布</h2>
                    </div>
                </div>
                <div v-if="typeBreakdown.length" class="breakdown-chart">
                    <div v-for="item in typeBreakdown" :key="item.type || 'other'" class="breakdown-row">
                        <span class="breakdown-label">{{ item.type || '其他' }}</span>
                        <div class="breakdown-bar-wrapper">
                            <div class="breakdown-bar" :style="{ width: `${Math.min((item.count / Math.max(...typeBreakdown.map(t => t.count), 1)) * 100, 100)}%` }"></div>
                        </div>
                        <span class="breakdown-value">{{ item.count }}<small> 部</small></span>
                    </div>
                </div>
                <div v-else class="dashboard-empty"><span class="dashboard-empty-icon">🎬</span><strong>还没有作品数据</strong><span>添加作品后会显示类型分布。</span></div>
            </article>

            <!-- ── Source Breakdown ── -->
            <article class="dashboard-panel">
                <div class="dashboard-section-heading">
                    <div>
                        <p class="eyebrow">SOURCE BREAKDOWN</p>
                        <h2>时间来源分布</h2>
                    </div>
                </div>
                <div v-if="sourceBreakdown.length" class="breakdown-chart">
                    <div v-for="item in sourceBreakdown" :key="item.source" class="breakdown-row">
                        <span class="breakdown-label breakdown-source" :class="item.source">{{ item.label }}</span>
                        <div class="breakdown-bar-wrapper">
                            <div class="breakdown-bar" :class="'bar-' + item.source" :style="{ width: `${Math.min((item.count / Math.max(...sourceBreakdown.map(t => t.count), 1)) * 100, 100)}%` }"></div>
                        </div>
                        <span class="breakdown-value">{{ item.count }}<small> 次</small></span>
                    </div>
                </div>
                <div v-else class="dashboard-empty"><span class="dashboard-empty-icon">⏱</span><strong>还没有观看记录</strong><span>开始记录后，这里会显示计时来源分布。</span></div>
            </article>
        </section>
    </main>
</template>

<style scoped>
.dashboard-page { color: var(--text); width: 100%; }
.dashboard-header { display: flex; align-items: flex-end; justify-content: space-between; gap: 24px; margin-bottom: 32px; }
.dashboard-header h1 { max-width: 620px; margin-bottom: 10px; }
.dashboard-subtitle { margin: 0; color: var(--text-secondary); font-size: 15px; }
.dashboard-refresh { flex: 0 0 auto; }
.dashboard-stat-grid { display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 16px; }
.dashboard-stat-card, .dashboard-panel { border: 1px solid var(--border); border-radius: var(--radius-lg); background: var(--card); box-shadow: var(--shadow); }
.dashboard-stat-card { min-height: 170px; padding: 24px; transition: all .25s ease; }
.dashboard-stat-card:hover, .dashboard-panel:hover { transform: translateY(-2px); box-shadow: var(--shadow-hover); }
.dashboard-stat-card-primary { border-color: var(--primary-light); background: var(--primary-light); }
.dashboard-stat-label { display: block; margin-bottom: 18px; color: var(--text-secondary); font-size: 13px; font-weight: 500; }
.dashboard-stat-card strong { display: block; margin-bottom: 14px; color: var(--text); font-size: 36px; font-weight: 600; line-height: 1.05; }
.dashboard-stat-card strong em { color: var(--text-secondary); font-size: 16px; font-style: normal; font-weight: 500; }
.dashboard-stat-card small { display: block; color: var(--text-tertiary); font-size: 13px; }
.range-panel { margin-top: 24px; }.dashboard-panel-subtitle{margin:6px 0 0;color:var(--text-secondary);font-size:14px}.range-controls{display:flex;align-items:end;gap:12px}.range-controls label{display:grid;gap:6px;color:var(--text-secondary);font-size:13px}.range-controls input{padding:10px;border:1px solid var(--border);border-radius:8px;color:var(--text);background:var(--bg)}.range-result{display:flex;align-items:baseline;gap:14px;margin-top:20px;padding-top:18px;border-top:1px solid var(--border)}.range-result strong{font-size:28px}.range-result span{color:var(--text-secondary);font-size:13px}.year-panel { margin-top: 24px; }
.month-chart { display: grid; grid-template-columns: repeat(12, minmax(0, 1fr)); gap: 12px; min-height: 220px; align-items: end; }
.month-column { display: flex; height: 220px; flex-direction: column; align-items: center; justify-content: flex-end; gap: 8px; }
.month-track { display: flex; width: 100%; height: 180px; align-items: flex-end; justify-content: center; border-bottom: 1px solid var(--border); }
.month-bar { width: min(28px, 65%); min-height: 3px; border-radius: 8px 8px 0 0; background: linear-gradient(180deg, var(--primary-hover), var(--primary)); }
.month-column span { color: var(--text-secondary); font-size: 12px; }
.dashboard-lower-grid { display: grid; grid-template-columns: minmax(0, 1.35fr) minmax(280px, .65fr); gap: 24px; margin-top: 24px; }
.dashboard-panel { padding: 24px; transition: all .25s ease; }
.dashboard-section-heading { display: flex; align-items: flex-start; justify-content: space-between; margin-bottom: 28px; }
.dashboard-section-heading .eyebrow { margin-bottom: 8px; }
.dashboard-section-heading h2 { margin: 0; font-size: 24px; }
.dashboard-section-index { color: var(--accent); font-size: 12px; font-weight: 700; }
.recent-watch { display: grid; grid-template-columns: 80px 1fr; align-items: center; gap: 20px; min-height: 100px; }
.recent-watch-cover { display: grid; width: 80px; height: 106px; place-items: center; overflow: hidden; border-radius: 10px; color: #fff; background: var(--primary); font-size: 28px; font-weight: 700; }
.recent-watch-cover img { width: 100%; height: 100%; object-fit: cover; }
.recent-watch h3 { margin-bottom: 6px; font-size: 20px; }
.recent-watch p { margin: 0; color: var(--text-secondary); font-size: 14px; }
.dashboard-empty { display: grid; min-height: 140px; place-items: center; align-content: center; gap: 6px; color: var(--text-secondary); text-align: center; }
.dashboard-empty-icon { font-size: 28px; }
.dashboard-empty span:last-child { color: var(--text-tertiary); font-size: 13px; }
.dashboard-note-panel { display: flex; min-height: 210px; flex-direction: column; justify-content: space-between; background: var(--card); }
.dashboard-note-panel blockquote { margin: 20px 0; color: var(--text); font-size: 20px; line-height: 1.6; }
.dashboard-note-panel > span { color: var(--text-tertiary); font-size: 12px; font-weight: 700; letter-spacing: .12em; }

/* ── Breakdown Charts ── */
.breakdown-chart { display: grid; gap: 14px; }
.breakdown-row {
  display: grid;
  grid-template-columns: 90px 1fr 60px;
  align-items: center;
  gap: 12px;
}
.breakdown-label { font-size: 13px; color: var(--text-secondary); font-weight: 500; }
.breakdown-bar-wrapper {
  height: 8px;
  border-radius: 999px;
  background: var(--border-light);
  overflow: hidden;
}
.breakdown-bar {
  height: 100%;
  border-radius: inherit;
  background: linear-gradient(90deg, var(--primary), var(--primary-hover));
  transition: width 0.5s ease;
}
.breakdown-bar.bar-actual { background: linear-gradient(90deg, #5C7C5A, #8FAB7A); }
.breakdown-bar.bar-manual { background: linear-gradient(90deg, #A68A64, #CBB38A); }
.breakdown-bar.bar-estimated { background: linear-gradient(90deg, #6B6BB0, #9B9BD0); }
.breakdown-value {
  font-size: 14px;
  font-weight: 600;
  color: var(--text);
  text-align: right;
}
.breakdown-value small { font-size: 11px; color: var(--text-tertiary); font-weight: 400; }
.breakdown-source {
  display: inline-flex;
  align-items: center;
  gap: 4px;
  padding: 2px 8px;
  border-radius: 999px;
  font-size: 12px;
  width: fit-content;
}
.breakdown-source.actual { color: #5C7C5A; background: rgba(92,124,90,0.12); }
.breakdown-source.manual { color: #A68A64; background: rgba(166,138,100,0.12); }
.breakdown-source.estimated { color: #6B6BB0; background: rgba(107,107,176,0.12); }
@media (max-width: 1024px) { .dashboard-stat-grid { grid-template-columns: repeat(2, minmax(0, 1fr)); } }
@media (max-width: 720px) { .range-controls{align-items:stretch;flex-direction:column}.range-controls button{width:100%}.month-chart { gap: 4px; } .dashboard-header { align-items: flex-start; flex-direction: column; } .dashboard-refresh { width: 100%; } .dashboard-lower-grid { grid-template-columns: 1fr; } }
</style>
