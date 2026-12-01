<script setup>
import { apiFetch } from "./api"
import { computed, onMounted, ref } from 'vue'

const report = ref({ year: '', totalMinutes: 0, totalHours: 0, totalSessions: 0, bestMonth: '', bestMonthMinutes: 0, months: [] })
const loading = ref(false)
const errorMessage = ref('')

const maxMinutes = computed(() => Math.max(...report.value.months.map(item => Number(item.minutes) || 0), 1))
const activeMonths = computed(() => report.value.months.filter(item => Number(item.minutes) > 0).length)

function formatDuration(minutes) {
  const value = Number(minutes) || 0
  const hours = Math.floor(value / 60)
  const rest = value % 60
  if (!hours) return `${rest} 分钟`
  if (!rest) return `${hours} 小时`
  return `${hours} 小时 ${rest} 分钟`
}

function monthLabel(value) {
  return value ? `${Number(value.slice(5, 7))}月` : ''
}

async function loadReport() {
  loading.value = true
  errorMessage.value = ''
  try {
    const response = await apiFetch('/api/statistics/year')
    const body = await response.json()
    if (!response.ok) throw new Error(body.message || '年度报告加载失败。')
    report.value = body
  } catch (error) {
    errorMessage.value = error.message
  } finally {
    loading.value = false
  }
}

onMounted(loadReport)
</script>

<template>
  <main class="report-page">
    <header class="report-header">
      <div>
        <p class="eyebrow">WATCHTIME / YEAR IN REVIEW</p>
        <h1>{{ report.year || '今年' }}，你把时间留给了故事。</h1>
        <p class="report-subtitle">这一年，每一次观看，都是你和故事相处过的证明。</p>
      </div>
      <button class="secondary-button" :disabled="loading" @click="loadReport">{{ loading ? '整理中…' : '刷新报告' }}</button>
    </header>

    <p v-if="errorMessage" class="message error">{{ errorMessage }}</p>

    <section class="report-stat-grid">
      <article class="report-stat-card report-stat-card-primary"><span>陪伴时长</span><strong>{{
        formatDuration(report.totalMinutes) }}</strong><small>约 {{ report.totalHours }} 小时</small></article>
      <article class="report-stat-card"><span>观看记录</span><strong>{{ report.totalSessions }}<em>
            次</em></strong><small>一次次按下播放键</small></article>
      <article class="report-stat-card"><span>有记录的月份</span><strong>{{ activeMonths }}<em>
            个月</em></strong><small>时间留下了自己的节奏</small></article>
      <article class="report-stat-card"><span>最投入的月份</span><strong>{{ monthLabel(report.bestMonth) || '—'
          }}</strong><small>{{ report.bestMonth ? formatDuration(report.bestMonthMinutes) : '还没有观看记录' }}</small>
      </article>
    </section>

    <section class="report-panel">
      <div class="report-section-heading">
        <div>
          <p class="eyebrow">A YEAR OF STORIES</p>
          <h2>每个月，都有一些故事陪着你</h2>
        </div><span>{{ report.year }}</span>
      </div>
      <div v-if="report.months.length" class="month-chart">
        <div v-for="month in report.months" :key="month.month" class="month-column">
          <div class="month-value">{{ month.minutes ? formatDuration(month.minutes) : '' }}</div>
          <div class="month-track">
            <div class="month-bar"
              :style="{ height: `${Math.max((month.minutes / maxMinutes) * 100, month.minutes ? 8 : 2)}%` }"></div>
          </div>
          <span>{{ monthLabel(month.month) }}</span>
        </div>
      </div>
      <div v-else class="report-empty">
        <span>🌱</span><strong>今年的第一段观看记忆，还在等你写下。</strong><small>记录一部作品，年度报告就会慢慢长出来。</small>
      </div>
    </section>

    <section class="report-note"><span class="report-note-mark">“</span>
      <p>重要的从来不只是看过多少，而是那些故事曾经在你的生活里，陪你走过一段路。</p><small>WATCHTIME / YOUR VIEWING JOURNAL</small>
    </section>
  </main>
</template>

<style scoped>
.report-page {
  width: 100%;
  color: var(--text);
}

.report-header {
  display: flex;
  align-items: flex-end;
  justify-content: space-between;
  gap: 24px;
  margin-bottom: 32px;
}

.report-header h1 {
  max-width: 720px;
  margin-bottom: 10px;
}

.report-subtitle {
  margin: 0;
  color: var(--text-secondary);
  font-size: 15px;
}

.report-stat-grid {
  display: grid;
  grid-template-columns: repeat(4, minmax(0, 1fr));
  gap: 16px;
}

.report-stat-card,
.report-panel {
  border: 1px solid var(--border);
  border-radius: var(--radius-lg);
  background: var(--card);
  box-shadow: var(--shadow);
}

.report-stat-card {
  min-height: 170px;
  padding: 24px;
}

.report-stat-card-primary {
  border-color: var(--primary-light);
  background: var(--primary-light);
}

.report-stat-card span,
.report-stat-card small {
  display: block;
  color: var(--text-secondary);
  font-size: 13px;
}

.report-stat-card span {
  margin-bottom: 18px;
}

.report-stat-card strong {
  display: block;
  margin-bottom: 14px;
  color: var(--text);
  font-size: 32px;
  line-height: 1.1;
}

.report-stat-card em {
  color: var(--text-secondary);
  font-size: 15px;
  font-style: normal;
  font-weight: 500;
}

.report-stat-card small {
  color: var(--text-tertiary);
}

.report-panel {
  margin-top: 24px;
  padding: 24px;
}

.report-section-heading {
  display: flex;
  justify-content: space-between;
  margin-bottom: 26px;
}

.report-section-heading h2 {
  margin: 0;
  font-size: 22px;
}

.report-section-heading>span {
  color: var(--accent);
  font-size: 13px;
}

.month-chart {
  display: grid;
  grid-template-columns: repeat(12, 1fr);
  gap: 12px;
  min-height: 250px;
  align-items: end;
}

.month-column {
  display: flex;
  min-width: 0;
  height: 250px;
  flex-direction: column;
  align-items: center;
  justify-content: flex-end;
  gap: 8px;
}

.month-value {
  min-height: 17px;
  color: var(--text-tertiary);
  font-size: 10px;
  writing-mode: vertical-rl;
  transform: rotate(180deg);
}

.month-track {
  display: flex;
  width: 100%;
  height: 180px;
  align-items: flex-end;
  justify-content: center;
  border-bottom: 1px solid var(--border);
}

.month-bar {
  width: min(28px, 65%);
  min-height: 3px;
  border-radius: 8px 8px 0 0;
  background: linear-gradient(180deg, var(--primary-hover), var(--primary));
  transition: height .4s ease;
}

.month-column>span {
  color: var(--text-secondary);
  font-size: 12px;
}

.report-empty {
  display: grid;
  min-height: 220px;
  place-items: center;
  align-content: center;
  gap: 8px;
  text-align: center;
  color: var(--text-secondary);
}

.report-empty span {
  font-size: 30px;
}

.report-empty small {
  color: var(--text-tertiary);
}

.report-note {
  display: grid;
  grid-template-columns: auto 1fr;
  column-gap: 16px;
  margin-top: 24px;
  padding: 28px 32px;
  border-radius: var(--radius-lg);
  background: var(--primary-light);
}

.report-note-mark {
  color: var(--primary);
  font-family: Georgia, serif;
  font-size: 52px;
  line-height: .8;
}

.report-note p {
  margin: 0;
  color: var(--text);
  font-size: 20px;
  line-height: 1.6;
}

.report-note small {
  grid-column: 2;
  margin-top: 12px;
  color: var(--text-tertiary);
  font-size: 11px;
  letter-spacing: .12em;
}

@media(max-width:1024px) {
  .report-stat-grid {
    grid-template-columns: repeat(2, minmax(0, 1fr));
  }
}

@media(max-width:720px) {
  .report-header {
    align-items: flex-start;
    flex-direction: column
  }

  .report-header button {
    width: 100%
  }

  .month-chart {
    gap: 4px
  }

  .report-note {
    padding: 24px 20px
  }

  .report-note p {
    font-size: 17px
  }
}
</style>
