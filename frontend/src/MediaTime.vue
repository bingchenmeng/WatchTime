<script setup>
import { apiFetch } from "./api"
import { computed, onMounted, ref } from 'vue'
import { RouterLink } from 'vue-router'

const items = ref([])
const loading = ref(false)
const errorMessage = ref('')
const watchedItems = computed(() => items.value.filter((item) => item.firstWatchedAt || item.status === 'completed'))
const unwatchedItems = computed(() => items.value.filter((item) => !item.firstWatchedAt && item.status !== 'completed'))
const totalMinutes = computed(() => items.value.reduce((sum, item) => sum + (Number(item.totalDuration) || 0), 0))
const totalHours = computed(() => Math.floor(totalMinutes.value / 60))
const timeCopies = ['回看你与每个故事相遇的时刻。', '时间向前走，观看过的片段替你记得。', '这是你和故事相遇、停留与告别的轨迹。']
const timeCopy = computed(() => timeCopies[Math.floor(Date.now() / 86400000) % timeCopies.length])

function formatDuration(minutes) {
    const value = Number(minutes) || 0
    const hours = Math.floor(value / 60)
    const rest = value % 60
    if (!hours) return `${rest} 分钟`
    if (!rest) return `${hours} 小时`
    return `${hours} 小时 ${rest} 分钟`
}

function formatDate(value) {
    if (!value) return '尚未观看'
    const date = new Date(value.replace(' ', 'T') + 'Z')
    if (Number.isNaN(date.getTime())) return value
    return date.toLocaleDateString('zh-CN', { year: 'numeric', month: 'long', day: 'numeric' })
}

function progressLabel(item) {
    if (!item.totalEpisodes) return '集数进度未设置'
    return `${item.watchedEpisodes || 0} / ${item.totalEpisodes} 集 · ${item.progressPercent || 0}%`
}

// ── Year/Month grouping ──
const groupedByTime = computed(() => {
    const groups = {}
    for (const item of watchedItems.value) {
        const dateStr = item.firstWatchedAt || item.lastWatchedAt
        if (!dateStr) continue
        const d = new Date(dateStr.replace(' ', 'T') + 'Z')
        if (isNaN(d.getTime())) continue
        const year = d.getFullYear()
        const month = d.getMonth() + 1
        const key = `${year}-${String(month).padStart(2, '0')}`
        if (!groups[key]) groups[key] = { year, month, label: `${year} 年 ${month} 月`, items: [] }
        groups[key].items.push(item)
    }
    // Sort keys reverse chronological
    const sorted = Object.keys(groups).sort().reverse()
    // Further group by year
    const yearGroups = []
    let currentYear = null
    let currentYearGroup = null
    for (const key of sorted) {
        const g = groups[key]
        if (g.year !== currentYear) {
            currentYear = g.year
            currentYearGroup = { year: g.year, months: [] }
            yearGroups.push(currentYearGroup)
        }
        currentYearGroup.months.push(g)
    }
    return yearGroups
})

async function loadStatistics() {
    loading.value = true
    errorMessage.value = ''
    try {
        const response = await apiFetch('/api/statistics/media')
        const body = await response.json()
        if (!response.ok) throw new Error(body.message || '加载时光失败。')
        items.value = Array.isArray(body) ? body : []
    } catch (error) {
        errorMessage.value = error.message
    } finally {
        loading.value = false
    }
}

onMounted(loadStatistics)
</script>

<template>
    <main class="time-page">
        <header class="time-topbar">
            <span class="time-mark">WATCHTIME / TIMELINE</span>
            <button class="quiet-button" :disabled="loading" @click="loadStatistics">{{ loading ? '整理中…' : '重新整理'
            }}</button>
        </header>
        <section class="time-intro">
            <div class="intro-copy">
                <p class="eyebrow">TIMELINE</p>
                <h1>时光</h1>
                <p>{{ timeCopy }}</p>
            </div>
            <div class="intro-note"><span>ARCHIVE</span><strong>{{ watchedItems.length }}</strong><small>段故事痕迹</small>
            </div>
        </section>
        <section class="time-overview">
            <div><strong>{{ watchedItems.length }}</strong><span>遇见过的作品</span><small>故事留下了痕迹</small></div>
            <div><strong>{{ totalMinutes }}<small> 分钟</small></strong><span>累计陪伴时间</span><small>与统计页一致，来自观看记录</small>
            </div>
            <div><strong>{{ unwatchedItems.length }}</strong><span>等待探索</span><small>还未打开的故事</small></div>
        </section>

        <p v-if="errorMessage" class="message error">{{ errorMessage }}</p>

        <!-- ── Year/Month Group Timeline ── -->
        <section v-if="groupedByTime.length" class="time-section">
            <div class="section-title"><span>01</span>
                <h2>故事经过生活</h2><i></i>
            </div>
            <div class="yearly-timeline">
                <div v-for="yearGroup in groupedByTime" :key="yearGroup.year" class="year-group">
                    <div class="year-heading">
                        <span class="year-number">{{ yearGroup.year }}</span>
                        <i></i>
                    </div>
                    <div class="month-groups">
                        <div v-for="monthGroup in yearGroup.months" :key="monthGroup.label" class="month-group">
                            <div class="month-label">{{ monthGroup.month }} 月</div>
                            <div class="time-card-grid memory-timeline">
                                <RouterLink v-for="item in monthGroup.items" :key="item.id" :to="`/media/${item.id}`"
                                    class="time-card watched-card">
                                    <div class="timeline-node">
                                        <span></span>
                                        <small>{{ formatDate(item.firstWatchedAt) }}</small>
                                    </div>
                                    <div class="time-card-cover">
                                        <img v-if="item.cover" :src="item.cover" :alt="item.title" />
                                        <span v-else>{{ item.title.slice(0, 1) }}</span>
                                    </div>
                                    <div class="time-card-body">
                                        <span class="time-card-type">{{ item.type }} · 已观看</span>
                                        <h3>{{ item.title }}</h3>
                                        <p class="timeline-label">陪伴 {{ item.totalDuration || 0 }} 分钟</p>
                                        <p class="episode-progress">{{ progressLabel(item) }}</p>
                                        <div v-if="item.totalEpisodes" class="episode-progress-bar" role="progressbar"
                                            :aria-valuenow="item.progressPercent || 0" aria-valuemin="0"
                                            aria-valuemax="100" :aria-label="`${item.title}观看进度`">
                                            <span :style="{ width: `${item.progressPercent || 0}%` }"></span>
                                        </div>
                                        <p class="memory-line">
                                            <span>第一次遇见 · {{ formatDate(item.firstWatchedAt) }}</span>
                                            <i></i>
                                            <span>最近重温 · {{ formatDate(item.lastWatchedAt) }}</span>
                                        </p>
                                        <p v-if="item.notes" class="time-memory">“{{ item.notes }}”</p>
                                    </div>
                                </RouterLink>
                            </div>
                        </div>
                    </div>
                </div>
            </div>
        </section>

        <section v-if="unwatchedItems.length" class="time-section waiting-section">
            <div class="section-title"><span>02</span>
                <h2>还未相遇的故事</h2><i></i>
            </div>
            <div class="waiting-list">
                <div v-for="item in unwatchedItems" :key="item.id" class="waiting-item">
                    <span class="waiting-mark">{{ item.title.slice(0, 1) }}</span><strong>{{ item.title
                    }}</strong><small>{{ item.type }} · 待观看</small>
                </div>
            </div>
        </section>
        <div v-if="!items.length && !loading" class="time-empty">还没有故事经过这里，先去作品里记录一部作品吧。</div>
    </main>
</template>

<style scoped>
.time-page {
    color: var(--text);
}

.watched-card {
    display: block;
    color: inherit;
    text-decoration: none;
}

.time-memory {
    margin: 14px 0 0;
    color: var(--text-secondary);
    font-family: Georgia, serif;
    font-size: 14px;
    line-height: 1.6;
}

.time-topbar {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 18px;
    padding-bottom: 28px;
    border-bottom: 1px solid var(--border);
}

.time-mark {
    color: var(--primary);
    font-size: 12px;
    font-weight: 800;
    letter-spacing: .12em;
}

.quiet-button {
    padding: 8px 12px;
    color: var(--primary);
    background: var(--primary-light);
    font-size: 12px;
}

.time-intro {
    display: flex;
    align-items: flex-end;
    justify-content: space-between;
    gap: 40px;
    padding: 72px 0 56px;
}

.time-intro h1 {
    margin-bottom: 18px;
    font-size: clamp(46px, 9vw, 94px);
    letter-spacing: -.06em;
    line-height: .95;
}

.intro-copy>p:last-child {
    margin-bottom: 0;
    color: var(--text-secondary);
    font-size: 18px;
}

.intro-note {
    min-width: 150px;
    padding: 18px 0 4px 24px;
    border-left: 2px solid var(--primary);
}

.intro-note span,
.intro-note small {
    display: block;
    color: var(--text-tertiary);
    font-size: 11px;
    letter-spacing: .14em;
}

.intro-note strong {
    display: block;
    margin: 6px 0 2px;
    color: var(--text);
    font-size: 42px;
    line-height: 1;
}

.time-overview {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 1px;
    overflow: hidden;
    border: 1px solid var(--border);
    border-radius: 18px;
    background: var(--border);
}

.time-overview>div {
    padding: 24px;
    background: var(--card);
}

.time-overview strong {
    display: block;
    margin-bottom: 8px;
    color: var(--text);
    font-size: 32px;
}

.time-overview strong small {
    font-size: 16px;
}

.time-overview span {
    color: var(--text-secondary);
    font-size: 13px;
}

.time-overview>div>small {
    display: block;
    margin-top: 8px;
    color: var(--text-tertiary);
    font-size: 12px;
}

.time-section {
    margin-top: 58px;
}

.section-title {
    display: flex;
    align-items: center;
    gap: 14px;
    margin-bottom: 22px;
}

.section-title>span {
    color: var(--primary);
    font-size: 12px;
    font-weight: 800;
    letter-spacing: .12em;
}

.section-title h2 {
    margin: 0;
    font-size: 24px;
}

.section-title i {
    flex: 1;
    height: 1px;
    background: var(--border);
}

/* ── Year/Month Timeline ── */
.yearly-timeline {
    display: grid;
    gap: 48px;
}

.year-group {
    display: grid;
    gap: 24px;
}

.year-heading {
    display: flex;
    align-items: center;
    gap: 16px;
    margin-bottom: 8px;
}

.year-number {
    font-size: 28px;
    font-weight: 700;
    color: var(--text);
    letter-spacing: -.03em;
}

.year-heading i {
    flex: 1;
    height: 1px;
    background: var(--border-light);
}

.month-groups {
    display: grid;
    gap: 32px;
}

.month-group {
    display: grid;
    gap: 16px;
}

.month-label {
    font-size: 14px;
    font-weight: 600;
    color: var(--text-secondary);
    letter-spacing: 0.08em;
    padding-left: 116px;
}

.time-card-grid {
    display: grid;
    gap: 16px;
}

.memory-timeline {
    position: relative;
    gap: 24px;
    padding-left: 116px;
}

.memory-timeline::before {
    position: absolute;
    top: 0;
    bottom: 0;
    left: 82px;
    width: 1px;
    background: var(--border);
    content: '';
}

.time-card {
    position: relative;
    display: grid;
    grid-template-columns: 142px 1fr;
    min-height: 210px;
    overflow: hidden;
    border: 1px solid var(--border);
    border-radius: 8px;
    background: var(--card);
    box-shadow: var(--shadow);
    transition: transform .25s ease, box-shadow .25s ease;
}

.time-card:hover {
    transform: translateY(-2px);
    box-shadow: 0 8px 24px rgba(0, 0, 0, .08);
}

.timeline-node {
    position: absolute;
    top: 22px;
    left: -116px;
    display: flex;
    align-items: center;
    gap: 10px;
    width: 100px;
    color: var(--text-tertiary);
    font-size: 11px;
    text-align: right;
}

.timeline-node span {
    position: absolute;
    right: -7px;
    width: 13px;
    height: 13px;
    border: 3px solid var(--card);
    border-radius: 50%;
    background: var(--primary);
    box-shadow: 0 0 0 1px var(--primary);
}

.timeline-node small {
    max-width: 76px;
    line-height: 1.35;
}

.time-card-cover {
    display: grid;
    min-height: 210px;
    place-items: center;
    overflow: hidden;
    color: #fff;
    background: var(--primary);
    font-size: 42px;
    font-weight: 800;
}

.time-card-cover img {
    width: 100%;
    height: 100%;
    object-fit: cover;
}

.time-card-body {
    padding: 24px 28px;
}

.time-card-type,
.timeline-label {
    color: var(--primary);
    font-size: 12px;
    font-weight: 800;
    letter-spacing: .08em;
    text-transform: uppercase;
}

.time-card-body h3 {
    margin: 10px 0 5px;
    font-size: 26px;
}

.timeline-label {
    margin: 0 0 16px;
    color: var(--text-tertiary);
    font-size: 11px;
    letter-spacing: .04em;
    text-transform: none;
}

.episode-progress {
    margin-bottom: 8px;
    color: var(--text-secondary);
    font-size: 13px;
}

.episode-progress-bar {
    height: 5px;
    overflow: hidden;
    border-radius: 999px;
    background: var(--border-light);
}

.episode-progress-bar span {
    display: block;
    height: 100%;
    border-radius: inherit;
    background: var(--primary);
}

.memory-line {
    display: flex;
    align-items: center;
    flex-wrap: wrap;
    gap: 8px;
    margin: 12px 0 0;
    color: var(--text-tertiary);
    font-size: 12px;
}

.memory-line i {
    width: 28px;
    height: 1px;
    background: var(--border);
}

.waiting-section {
    margin-top: 58px;
}

.waiting-list {
    display: grid;
    grid-template-columns: repeat(auto-fill, minmax(240px, 1fr));
    gap: 10px;
}

.waiting-item {
    display: grid;
    grid-template-columns: 38px 1fr;
    align-items: center;
    column-gap: 12px;
    padding: 14px;
    border: 1px solid var(--border);
    border-radius: 14px;
    background: var(--card);
}

.waiting-item .waiting-mark {
    display: grid;
    grid-row: span 2;
    width: 38px;
    height: 38px;
    place-items: center;
    border-radius: 10px;
    color: var(--text-secondary);
    background: var(--border);
    font-weight: 800;
}

.waiting-item strong {
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
}

.waiting-item small {
    margin-top: 3px;
    color: var(--text-tertiary);
}

.time-empty {
    padding: 70px 0;
    color: var(--text-tertiary);
    text-align: center;
}

@media (max-width: 640px) {
    .time-page {
        padding: 0 0 60px;
    }

    .time-topbar {
        align-items: flex-start;
        flex-wrap: wrap;
    }

    .time-mark {
        order: -1;
        width: 100%;
    }

    .time-intro {
        display: block;
        padding: 54px 0 38px;
    }

    .intro-note {
        margin-top: 28px;
    }

    .time-overview {
        grid-template-columns: 1fr;
    }

    .time-card {
        grid-template-columns: 92px 1fr;
    }

    .memory-timeline {
        gap: 16px;
        padding-left: 0;
    }

    .memory-timeline::before,
    .timeline-node {
        display: none;
    }

    .month-label {
        padding-left: 0;
    }

    .time-card-cover {
        min-height: 180px;
    }

    .time-card-body {
        padding: 18px;
    }

    .time-card-body h3 {
        font-size: 20px;
    }
}

/*
* Hogwarts Archive Dossier
*
* 时光页不使用不规则羊皮纸裁切，
* 而是使用稳定的档案卷宗样式。
*
* 这样时间线中的节点、日期和卡片可以完整展示，
* 同时仍然保留霍格沃茨档案馆的视觉风格。
*/
.time-page {
    position: relative;
    width: 100%;
    max-width: 100%;
    min-width: 0;
    padding: 34px 38px 56px;

    color: var(--hw-ink, #30231e);

    background:
        linear-gradient(90deg,
            rgba(118, 82, 38, .12),
            transparent 8%,
            transparent 92%,
            rgba(118, 82, 38, .12)),
        url('/assets/themes/parchment2.svg') center / cover repeat;

    border: 1px solid rgba(118, 82, 38, .62);

    box-shadow:
        0 12px 30px rgba(47, 29, 18, .18),
        inset 0 0 32px rgba(104, 68, 31, .08);
}

/*
* 内侧档案边框。
* 只负责装饰，不参与裁切。
*/
.time-page::before {
    content: '';
    position: absolute;
    inset: 10px;
    z-index: 0;
    pointer-events: none;
    border: 1px solid rgba(149, 101, 34, 0.42);
}

/*
* 纸张纹理。
* 透明度保持较低，避免影响文字可读性。
*/
.time-page::after {
    content: '';
    position: absolute;
    inset: 0;
    z-index: 0;
    pointer-events: none;
    opacity: 0.16;
    background-image:
        url('/src/assets/themes/paper-noise.svg'),
        repeating-linear-gradient(90deg,
            transparent 0 8px,
            rgba(103, 68, 31, 0.035) 9px,
            transparent 11px);
    background-size:
        150px 150px,
        100% 100%;
    mix-blend-mode: multiply;
}

/*
* 所有时光页内容位于装饰层之上。
*/
.time-page>* {
    position: relative;
    z-index: 1;
}

/*
* 档案页顶部增加一条细金色标识线，
* 替代普通卷轴顶部的视觉重量。
*/
.time-page .time-topbar {
    position: relative;
    padding-top: 8px;
}

.time-page .time-topbar::before {
    content: '';
    position: absolute;
    top: 0;
    left: 0;
    width: 72px;
    height: 3px;
    background: var(--hw-gold, #b88a3b);
}

/*
* 时光页使用较稳定的直角/小圆角，
* 与档案卷宗风格保持一致。
*/
.time-page .time-overview {
    border-radius: 6px;
    background: rgba(118, 82, 38, 0.42);
}

.time-page .time-overview>div {
    background: rgba(244, 231, 202, 0.72);
}

/*
* 时间线卡片使用深色档案卡，
* 不再依赖外层纸张的裁切边缘。
*/
.time-page .time-card {
    border-color: rgba(149, 101, 34, 0.55);
    border-radius: 6px;
    background:
        linear-gradient(135deg,
            rgba(64, 38, 31, 0.98),
            rgba(42, 27, 23, 0.98));
    box-shadow:
        0 6px 16px rgba(55, 28, 16, 0.18),
        inset 0 0 0 1px rgba(224, 189, 114, 0.16);
}

.time-page .time-card:hover {
    border-color: var(--hw-gold-light, #e0bd72);
    box-shadow:
        0 9px 22px rgba(55, 28, 16, 0.26),
        0 0 0 1px rgba(224, 189, 114, 0.14);
}

/*
* 深色卡片中的文字使用浅米色。
*/
.time-page .time-card h3,
.time-page .time-card strong {
    color: var(--hw-cream, #fff1ce);
}

.time-page .time-card p,
.time-page .time-card span {
    color: #dbc397;
}

.time-page .time-card .time-card-type,
.time-page .time-card .timeline-label {
    color: var(--hw-gold-light, #e0bd72);
}

/*
* 时间节点使用金色圆点和细线，
* 不再依赖卡片外侧被裁切的区域。
*/
.time-page .memory-timeline::before {
    background: rgba(149, 101, 34, 0.54);
}

.time-page .timeline-node {
    color: var(--hw-muted, #705d4b);
}

.time-page .timeline-node span {
    border-color: var(--hw-paper, #ead9b8);
    background: var(--hw-gold, #b88a3b);
    box-shadow:
        0 0 0 1px var(--hw-gold, #b88a3b),
        0 0 0 4px rgba(184, 138, 59, 0.12);
}

/*
* 年份和月份标题使用更明确的档案层级。
*/
.time-page .year-number {
    color: var(--hw-ink, #30231e);
    font-family: Georgia, serif;
}

.time-page .month-label,
.time-page .time-card-type,
.time-page .section-title>span {
    color: var(--hw-purple, #62469b);
}

.time-page .year-heading i,
.time-page .section-title i {
    background: rgba(118, 82, 38, 0.42);
}

/*
* 等待观看列表也使用档案页风格，
* 避免和时光卡片使用完全不同的视觉语言。
*/
.time-page .waiting-item {
    border-color: rgba(149, 101, 34, 0.44);
    border-radius: 6px;
    background: rgba(244, 231, 202, 0.68);
}

.time-page .waiting-item .waiting-mark {
    color: var(--hw-cream, #fff1ce);
    background: var(--hw-wood-2, #40261f);
}

.time-page .waiting-item strong {
    color: var(--hw-ink, #30231e);
}

.time-page .waiting-item small {
    color: var(--hw-muted, #705d4b);
}

/*
* 不允许时间线内容自身产生横向溢出。
* 这不会影响外层页面的主题装饰。
*/
.time-page,
.time-page *,
.time-card-grid,
.time-card,
.time-card-body {
    box-sizing: border-box;
    min-width: 0;
}

.time-card-grid {
    width: 100%;
    max-width: 100%;
}

.time-card-body {
    overflow: hidden;
}

.time-card-body h3,
.time-card-body p,
.time-card-body span {
    overflow-wrap: anywhere;
}

</style>
