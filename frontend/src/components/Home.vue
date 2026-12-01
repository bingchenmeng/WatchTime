<script setup>
import { apiFetch } from "../api"
import { computed, onMounted, ref } from 'vue'
import { useRouter } from 'vue-router'
import WatchControl from './WatchControl.vue'
import WatchHistory from './WatchHistory.vue'
import ThemeCard from './theme/ThemeCard.vue'
import ThemeButton from './theme/ThemeButton.vue'

const loading = ref(false)
const saving = ref(false)
const errorMessage = ref('')
const successMessage = ref('')
const dashboard = ref({ totalMinutes: 0, todayMinutes: 0, monthMinutes: 0, totalSessions: 0 })
const mediaItems = ref([])
const mediaLoading = ref(false)
const editingMediaId = ref(null)
const editMedia = ref({ title: '', type: 'Other', cover: '', totalEpisodes: '', episodeDuration: '', status: 'want_to_watch', description: '', notes: '' })
const activeSessionId = ref(null)
const activeSessionStartTime = ref(null)
const records = ref([])
const completionEvent = ref(null)
const randomMemory = ref(null)
const celebrationModal = ref(null)
const celebrationNote = ref('')
const activeSessionStorageKey = 'watchtime.active-session'
const router = useRouter()

// ── Dynamic Hero ──
const hour = new Date().getHours()
const isLateNight = hour >= 23 || hour < 4
const isNight = hour >= 18 || hour < 6
const isMorning = hour >= 6 && hour < 12
const month = new Date().getMonth()

const timeGreeting = computed(() => {
  if (isLateNight) return ['◐', '夜深了，故事也该暂时收起。']
  if (isNight) return ['✦', '今晚，继续记录与故事相遇的时光。']
  if (isMorning) return ['○', '早安，新的故事正在等待开启。']
  return ['✧', '午后时光，适合与故事相遇。']
})

const totalMinutes = computed(() => dashboard.value.totalMinutes || 0)
const totalDays = computed(() => Math.floor(totalMinutes.value / 60 / 24))
const totalHoursInDay = computed(() => Math.floor((totalMinutes.value % (24 * 60)) / 60))

const topCompanions = ref([])
const continueItems = ref([])
const wantToWatchItems = ref([])
const mediaCount = ref(0)
const lastWatched = ref(null)

// ── Quote 系统 ──
const quotes = [
  { text: '电影结束了，故事没有。', source: 'WatchTime' },
  { text: 'Every frame is another memory.', source: 'WatchTime' },
  { text: '今天也留下了一段新的故事。', source: 'WatchTime' },
  { text: '最好的电影，是看完后还想再活一遍的。', source: 'WatchTime' },
  { text: '你花在故事上的时间，组成了你。', source: 'WatchTime' },
  { text: '屏幕暗下去的那一刻，故事才开始发光。', source: 'WatchTime' },
  { text: '每一次专注的观看，都是给自己留出的时间。', source: 'WatchTime' },
  { text: '有些故事，看完以后就住进了心里。', source: 'WatchTime' },
]
const todayQuote = ref(quotes[Math.floor(Math.random() * quotes.length)])

async function loadDashboard() {
  try {
    const res = await apiFetch('/api/dashboard')
    const body = await res.json()
    if (res.ok) dashboard.value = { ...dashboard.value, ...body }
  } catch { }
}

async function loadTopCompanions() {
  try {
    const res = await apiFetch('/api/statistics/media')
    const body = await res.json()
    if (!res.ok) return
    const arr = Array.isArray(body) ? body : []
    mediaCount.value = arr.length
    const completed = [...arr].filter(m => m.status === 'completed')
    completed.sort((a, b) => (b.totalDuration || 0) - (a.totalDuration || 0))
    topCompanions.value = completed.slice(0, 6)
    continueItems.value = arr.filter(m => m.status === 'watching')
    wantToWatchItems.value = arr.filter(m => m.status === 'want_to_watch').sort(() => Math.random() - 0.5).slice(0, 8)
    await loadRandomMemory()
  } catch { }
}

async function loadRandomMemory() {
  try {
    const res = await apiFetch('/api/random-memory')
    const body = await res.json()
    if (res.ok && body && body.id) randomMemory.value = body
  } catch { }
}

async function saveCelebrationNote() {
  if (!celebrationModal.value) return
  try {
    const getRes = await apiFetch(`/api/media/${celebrationModal.value.id}`)
    if (getRes.ok) {
      const existing = await getRes.json()
      await apiFetch(`/api/media/${celebrationModal.value.id}`, {
        method: 'PUT', headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          ...existing,
          notes: celebrationNote.value.trim() || existing.notes,
        }),
      })
    }
  } catch { }
  celebrationModal.value = null
  celebrationNote.value = ''
  await loadTopCompanions()
}

async function loadHistory() {
  try {
    const res = await apiFetch('/api/watch/history')
    const body = await res.json()
    if (res.ok) {
      records.value = body.data || []
      if (records.value.length > 0) {
        lastWatched.value = records.value[0]
      }
    }
  } catch { errorMessage.value = '加载历史失败' }
}

async function loadMediaItems() {
  mediaLoading.value = true
  try {
    const res = await apiFetch('/api/media')
    const body = await res.json()
    if (res.ok) mediaItems.value = Array.isArray(body) ? body : []
  } catch { errorMessage.value = '加载作品失败' }
  finally { mediaLoading.value = false }
}

async function restoreActiveSession() {
  try {
    const res = await apiFetch('/api/watch/active')
    const body = await res.json()
    if (res.ok && body) {
      activeSessionId.value = body.id
      activeSessionStartTime.value = body.startTime || null
      localStorage.setItem(activeSessionStorageKey, JSON.stringify({ sessionId: body.id }))
    } else {
      activeSessionId.value = null
      localStorage.removeItem(activeSessionStorageKey)
    }
  } catch { }
}

function clearMessages() { errorMessage.value = ''; successMessage.value = '' }

async function handleStart(mediaId, episode) {
  clearMessages(); saving.value = true
  try {
    const res = await apiFetch('/api/watch/start', {
      method: 'POST', headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ mediaId, episode }),
    })
    const body = await res.json()
    if (!res.ok) throw new Error(body.message || '开始失败。')
    activeSessionId.value = body.sessionId
    const activeRes = await apiFetch('/api/watch/active')
    const activeBody = await activeRes.json()
    activeSessionStartTime.value = activeBody.startTime || null
    localStorage.setItem(activeSessionStorageKey, JSON.stringify({ sessionId: body.sessionId, mediaId }))
    successMessage.value = '📺 开始观看'
    await loadMediaItems()
  } catch (e) { errorMessage.value = e.message }
  finally { saving.value = false }
}

async function handleEnd(sessionId, episode, remark) {
  clearMessages(); saving.value = true
  try {
    const res = await apiFetch('/api/watch/end', {
      method: 'POST', headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ sessionId, episode, remark }),
    })
    const body = await res.json()
    if (!res.ok) throw new Error(body.message || '结束失败。')
    activeSessionId.value = null
    activeSessionStartTime.value = null
    localStorage.removeItem(activeSessionStorageKey)
    if (body.completed) {
      celebrationModal.value = body
      celebrationNote.value = ''
    } else {
      successMessage.value = '✨ 已保存'
    }
    await loadHistory(); await loadDashboard(); await loadTopCompanions(); await loadMediaItems()
  } catch (e) { errorMessage.value = e.message }
  finally { saving.value = false }
}

function startEditingMedia(item) {
  editingMediaId.value = item.id
  editMedia.value = {
    title: item.title, type: item.type, cover: item.cover || '',
    totalEpisodes: item.totalEpisodes || '', episodeDuration: item.episodeDuration || '',
    status: item.status, description: item.description || '', notes: item.notes || '',
  }
}

function cancelEditingMedia() { editingMediaId.value = null }

async function saveMedia() {
  clearMessages()
  if (!editMedia.value.title.trim()) { errorMessage.value = '标题不能为空。'; return }
  mediaLoading.value = true
  try {
    const res = await apiFetch(`/api/media/${editingMediaId.value}`, {
      method: 'PUT', headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({
        ...editMedia.value,
        notes: editMedia.value.description || '',
        totalEpisodes: Number(editMedia.value.totalEpisodes) || 0,
        episodeDuration: Number(editMedia.value.episodeDuration) || 0,
      }),
    })
    if (!res.ok) throw new Error('保存失败。')
    editingMediaId.value = null
    successMessage.value = '✏️ 已更新'
    await loadMediaItems(); await loadDashboard(); await loadTopCompanions()
  } catch (e) { errorMessage.value = e.message }
  finally { mediaLoading.value = false }
}

async function handleAddNew(media) {
  clearMessages(); saving.value = true
  try {
    const res = await apiFetch('/api/media', {
      method: 'POST', headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({
        title: media.title, type: media.type, cover: media.cover || '',
        totalEpisodes: Number(media.totalEpisodes) || 0,
        episodeDuration: Number(media.episodeDuration) || 0,
        description: media.description || '',
      }),
    })
    const body = await res.json()
    if (!res.ok) throw new Error(body.message || '添加失败。')
    successMessage.value = body.updated ? `「${media.title}」已更新` : `「${media.title}」已添加`
    await loadMediaItems(); await loadDashboard(); await loadTopCompanions()
  } catch (e) { errorMessage.value = e.message }
  finally { saving.value = false }
}

function formatDuration(mins) {
  mins = Number(mins) || 0
  const h = Math.floor(mins / 60)
  const m = mins % 60
  if (!h) return `${m} 分钟`
  if (!m) return `${h} 小时`
  return `${h} 小时 ${m} 分钟`
}

function goTo(path) {
  router.push(path)
}

onMounted(() => {
  restoreActiveSession()
  loadMediaItems()
  loadHistory()
  loadDashboard()
  loadTopCompanions()
})
</script>

<template>
  <!-- ── Dynamic Hero ── -->
  <section class="hero-section">
    <div class="hero-content">
      <p class="hero-emoji">{{ isLateNight ? '🌙' : isNight ? '🌙' : isMorning ? '☀️' : '☀️' }}</p>
      <p class="eyebrow">WATCHTIME</p>
      <h1 class="hero-headline">
        <span class="hero-greeting">{{ timeGreeting[1] }}</span>
      </h1>
      <p class="hero-verse">
        这些故事，陪你走过了
        <span class="hero-number">{{ Math.floor(totalMinutes / 60) }}</span> 小时
        <span class="hero-number">{{ totalMinutes % 60 }}</span> 分钟
      </p>
    </div>
    <div class="hero-illustration">
      <div class="hero-ring">
        <span class="hero-ring-text">{{ totalDays }}d</span>
      </div>
    </div>
  </section>

  <!-- ── Quote Card ── -->
  <section class="quote-card">
    <blockquote>{{ todayQuote.text }}</blockquote>
    <span class="quote-source">— {{ todayQuote.source }}</span>
  </section>

  <!-- ── Summary Cards ── -->
  <section class="summary-grid">
    <ThemeCard variant="stat" class="summary-card" @click="goTo('/dashboard')">
      <span class="summary-icon">⏱</span>
      <div class="summary-body">
        <strong>{{ formatDuration(totalMinutes) }}</strong>
        <span>累计陪伴时间</span>
      </div>
    </ThemeCard>
    <ThemeCard variant="stat" class="summary-card" @click="goTo('/works')">
      <span class="summary-icon">📚</span>
      <div class="summary-body">
        <strong>{{ mediaCount }}</strong>
        <span>记录的作品</span>
      </div>
    </ThemeCard>
    <ThemeCard variant="stat" class="summary-card" @click="goTo('/time')">
      <span class="summary-icon">◷</span>
      <div class="summary-body">
        <strong>{{ records.length }}</strong>
        <span>观看记录</span>
      </div>
    </ThemeCard>
    <ThemeCard variant="stat" class="summary-card" @click="goTo('/dashboard')">
      <span class="summary-icon">📊</span>
      <div class="summary-body">
        <strong>{{ formatDuration(dashboard.todayMinutes || 0) }}</strong>
        <span>今日观看</span>
      </div>
    </ThemeCard>
  </section>

  <!-- ── Continue Watching ── -->
  <section v-if="continueItems.length" class="continue-section">
    <div class="section-label">▶ 正在观看</div>
    <div class="continue-list">
      <RouterLink v-for="item in continueItems" :key="item.id" :to="`/media/${item.id}`" class="continue-card">
        <div class="continue-cover">
          <img v-if="item.cover" :src="item.cover" :alt="item.title" @error="$event.target.style.display = 'none'" />
          <span v-else>{{ item.title[0] }}</span>
        </div>
        <div class="continue-info">
          <strong>{{ item.title }}</strong>
          <span class="continue-meta">
            {{ item.watchedEpisodes || 0 }}/{{ item.totalEpisodes || '?' }} 集
            · {{ item.progressPercent || 0 }}%
          </span>
          <div class="continue-bar">
            <span :style="{ width: Math.min((item.progressPercent || 0), 100) + '%' }"></span>
          </div>
        </div>
      </RouterLink>
    </div>
  </section>

  <!-- ── Recent History ── -->
  <section v-if="records.length" class="recent-section">
    <div class="section-label">🕐 最近观看</div>
    <div class="recent-list">
      <div v-for="record in records.slice(0, 5)" :key="record.id" class="recent-item"
        @click="goTo(`/media/${record.mediaId}`)">
        <span class="recent-icon">▶</span>
        <div class="recent-info">
          <strong>{{ record.title }}</strong>
          <span>{{ record.duration || 0 }} 分钟</span>
        </div>
        <span class="recent-time">{{ new Date((record.startTime || '').replace(' ', 'T') + 'Z').toLocaleString('zh-CN',
          { month: 'short', day: 'numeric', hour: '2-digit', minute: '2-digit' }) }}</span>
      </div>
    </div>
  </section>

  <!-- ── Quick Nav ── -->
  <section class="quick-nav">
    <RouterLink to="/time" class="quick-nav-card">
      <span class="quick-nav-icon">◷</span>
      <strong>时光时间线</strong>
      <small>回看每个故事与你相遇的时刻</small>
    </RouterLink>
    <RouterLink to="/dashboard" class="quick-nav-card">
      <span class="quick-nav-icon">⌁</span>
      <strong>观看统计</strong>
      <small>真实记录下来的观看时间</small>
    </RouterLink>
  </section>

  <p v-if="errorMessage" class="message error">{{ errorMessage }}</p>
  <p v-if="successMessage" class="message success">{{ successMessage }}</p>

  <!-- ── Watch control + history ── -->
  <section class="content-grid">
    <WatchControl :media-items="mediaItems" :active-session-id="activeSessionId" :start-time="activeSessionStartTime"
      :saving="saving" @start="handleStart" @end="handleEnd" />
    <WatchHistory :records="records" :loading="loading" :error-message="errorMessage" :success-message="successMessage"
      @refresh="loadHistory" />
  </section>

  <!-- ── Want to Watch ── -->
  <section v-if="mediaItems.filter(m => m.status === 'want_to_watch').length" class="want-section">
    <div class="section-label">📋 待观看</div>
    <div class="want-list">
      <div v-for="item in wantToWatchItems" :key="item.id" class="want-item" @click="goTo(`/media/${item.id}`)">
        <div class="want-cover">
          <img v-if="item.cover" :src="item.cover" :alt="item.title" @error="$event.target.style.display = 'none'" />
          <span v-else>{{ item.title[0] }}</span>
        </div>
        <div class="want-info">
          <strong>{{ item.title }}</strong>
          <span>{{ item.type || '未分类' }}</span>
        </div>
      </div>
    </div>
  </section>

  <!-- ── Random Memory ── -->
  <section v-if="randomMemory" class="memory-card">
    <div class="section-label">🎲 随机回忆</div>
    <div class="memory-content" @click="goTo(`/media/${randomMemory.id}`)">
      <div class="memory-cover" v-if="randomMemory.cover">
        <img :src="randomMemory.cover" :alt="randomMemory.title" @error="$event.target.style.display = 'none'" />
      </div>
      <div class="memory-info">
        <strong>{{ randomMemory.title }}</strong>
        <span class="memory-time">陪伴了你 {{ formatDuration(randomMemory.totalDuration) }}</span>
        <p v-if="randomMemory.notes" class="memory-notes">📝 {{ randomMemory.notes }}</p>
      </div>
    </div>
  </section>

  <!-- ── Celebration Modal ── -->
  <Teleport to="body">
    <div v-if="celebrationModal" class="modal-overlay" @click.self="celebrationModal = null">
      <div class="modal-card">
        <div class="modal-emoji">🌿</div>
        <p class="eyebrow">A STORY HAS ENDED</p>
        <h2>今天，你陪它走到了故事的终点。</h2>
        <p class="modal-title">《{{ celebrationModal.title }}》</p>
        <p class="modal-stats">{{ celebrationModal.episodes }} 集 · {{ formatDuration(celebrationModal.duration) }}</p>
        <p class="completion-copy">这是你们共同度过的时间。故事结束了，回忆可以慢慢写下。</p>
        <div class="modal-note-field"><textarea v-model="celebrationNote" rows="3"
            placeholder="先留下一句话，完整回忆以后再写…"></textarea></div>
        <div class="modal-actions">
          <button class="secondary-button" @click="celebrationModal = null">以后再写</button>
          <button class="quiet-action"
            @click="router.push(`/media/${celebrationModal.id}`); celebrationModal = null">去作品档案</button>
          <button class="primary-button" @click="saveCelebrationNote">留下一句话</button>
        </div>
      </div>
    </div>
  </Teleport>

  <!-- ── Top companions ── -->
  <section v-if="topCompanions.length" class="companions-section">
    <div class="section-label">陪伴最久的作品</div>
    <div class="companion-list">
      <div v-for="item in topCompanions" :key="item.id" class="companion-row">
        <span class="companion-rank">{{ topCompanions.indexOf(item) + 1 }}</span>
        <div class="companion-cover" v-if="item.cover">
          <img :src="item.cover" :alt="item.title" @error="$event.target.style.display = 'none'" />
        </div>
        <div class="companion-cover" v-else>
          <span>{{ item.title[0] }}</span>
        </div>
        <div class="companion-info">
          <span class="companion-title">{{ item.title }}</span>
          <span class="companion-time">{{ formatDuration(item.totalDuration) }}</span>
        </div>
        <div class="companion-bar-wrapper">
          <span class="companion-bar"
            :style="{ width: (item.totalDuration / topCompanions[0].totalDuration * 100) + '%' }"></span>
        </div>
      </div>
    </div>
  </section>
</template>

<style scoped>
.hero-section {
  display: flex;
  align-items: flex-end;
  justify-content: space-between;
  gap: 48px;
  margin-bottom: 24px;
  padding: 44px 36px 32px;
  background: var(--card);
  border: 1px solid var(--border);
  border-radius: var(--radius-lg);
  box-shadow: var(--shadow);
}

.hero-content {
  flex: 1;
}

.hero-emoji {
  font-size: 28px;
  margin-bottom: 4px;
}

.hero-headline {
  font-size: clamp(20px, 3vw, 28px);
  font-weight: 500;
  color: var(--text);
  margin-bottom: 8px;
  line-height: 1.3;
}

.hero-greeting {
  font-weight: 400;
  color: var(--text-secondary);
}

:global(.theme-hogwarts .hero-headline),
:global(.theme-hogwarts .hero-verse) {
  color: #30231e;
}

:global(.theme-hogwarts .hero-greeting) {
  color: #514036;
}

:global(.theme-hogwarts .summary-card strong),
:global(.theme-hogwarts .continue-card strong),
:global(.theme-hogwarts .recent-item strong),
:global(.theme-hogwarts .memory-card strong) {
  color: #fff1ce;
}

:global(.theme-hogwarts .summary-card span),
:global(.theme-hogwarts .continue-meta),
:global(.theme-hogwarts .recent-info span),
:global(.theme-hogwarts .recent-time),
:global(.theme-hogwarts .memory-time) {
  color: #dbc397;
}

.hero-verse {
  font-size: clamp(16px, 2.5vw, 22px);
  color: var(--text);
  font-weight: 600;
}

.hero-number {
  font-weight: 700;
  color: var(--primary);
}

.hero-illustration {
  flex-shrink: 0;
}

.hero-ring {
  width: 80px;
  height: 80px;
  border-radius: 50%;
  display: grid;
  place-items: center;
  border: 3px solid var(--primary);
  color: var(--primary);
  font-size: 20px;
  font-weight: 700;
}

/* ── Quote ── */
.quote-card {
  padding: 22px 28px;
  margin-bottom: 24px;
  border: 1px solid var(--border);
  border-radius: var(--radius);
  background: var(--card);
  box-shadow: var(--shadow);
}

.quote-card blockquote {
  margin: 0 0 6px;
  font-size: 16px;
  font-style: italic;
  color: var(--text-secondary);
  line-height: 1.5;
}

.quote-source {
  font-size: 12px;
  color: var(--text-tertiary);
}

/* ── Summary Cards ── */
.summary-grid {
  display: grid;
  grid-template-columns: repeat(4, 1fr);
  gap: 12px;
  margin-bottom: 28px;
}

.summary-card {
  display: flex;
  align-items: center;
  gap: 14px;
  padding: 18px 20px;
  border: 1px solid var(--border);
  border-radius: var(--radius-lg);
  background: var(--card);
  box-shadow: var(--shadow);
  cursor: pointer;
  transition: all 0.2s ease;
}

.summary-card:hover {
  transform: translateY(-2px);
  box-shadow: var(--shadow-hover);
  border-color: var(--primary-light);
}

.summary-icon {
  font-size: 24px;
  flex-shrink: 0;
}

.summary-body strong {
  display: block;
  font-size: 20px;
  font-weight: 700;
  color: var(--text);
}

.summary-body span {
  display: block;
  margin-top: 2px;
  font-size: 12px;
  color: var(--text-tertiary);
}

/* ── Continue Watching ── */
.continue-section {
  margin-bottom: 24px;
}

.section-label {
  font-size: 12px;
  font-weight: 600;
  text-transform: uppercase;
  letter-spacing: 0.08em;
  color: var(--text-tertiary);
  margin-bottom: 10px;
}

.continue-list {
  display: grid;
  gap: 10px;
}

.continue-card {
  display: flex;
  gap: 16px;
  align-items: center;
  padding: 14px;
  border: 1px solid var(--border);
  border-radius: var(--radius-lg);
  background: var(--card);
  box-shadow: var(--shadow);
  text-decoration: none;
  transition: all 0.2s;
}

.continue-card:hover {
  transform: translateY(-2px);
  box-shadow: var(--shadow-hover);
}

.continue-cover {
  width: 60px;
  height: 80px;
  border-radius: 8px;
  overflow: hidden;
  background: var(--border);
  display: grid;
  place-items: center;
  font-size: 24px;
  font-weight: 700;
  color: var(--text-tertiary);
  flex-shrink: 0;
}

.continue-cover img {
  width: 100%;
  height: 100%;
  object-fit: cover;
}

.continue-info {
  flex: 1;
  min-width: 0;
}

.continue-info strong {
  display: block;
  font-size: 16px;
  color: var(--text);
  margin-bottom: 4px;
}

.continue-meta {
  font-size: 12px;
  color: var(--text-tertiary);
}

.continue-bar {
  height: 4px;
  border-radius: 999px;
  background: var(--border-light);
  margin-top: 6px;
  overflow: hidden;
}

.continue-bar span {
  display: block;
  height: 100%;
  border-radius: inherit;
  background: var(--primary);
  transition: width 0.3s;
}

/* ── Recent History ── */
.recent-section {
  margin-bottom: 24px;
}

.recent-list {
  display: grid;
  gap: 8px;
}

.recent-item {
  display: flex;
  align-items: center;
  gap: 12px;
  padding: 12px 14px;
  border: 1px solid var(--border);
  border-radius: var(--radius);
  background: var(--card);
  cursor: pointer;
  transition: all 0.2s;
}

.recent-item:hover {
  border-color: var(--primary-light);
  box-shadow: var(--shadow);
}

.recent-icon {
  font-size: 12px;
  color: var(--text-tertiary);
  flex-shrink: 0;
  width: 20px;
  text-align: center;
}

.recent-info {
  flex: 1;
  min-width: 0;
}

.recent-info strong {
  display: block;
  font-size: 14px;
  color: var(--text);
}

.recent-info span {
  font-size: 12px;
  color: var(--text-tertiary);
}

.recent-time {
  font-size: 12px;
  color: var(--text-tertiary);
  white-space: nowrap;
  flex-shrink: 0;
}

/* ── Quick nav ── */
.quick-nav {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 12px;
  margin-bottom: 24px;
}

.quick-nav-card {
  display: grid;
  gap: 4px;
  padding: 18px 20px;
  border: 1px solid var(--border);
  border-radius: var(--radius-lg);
  background: var(--card);
  box-shadow: var(--shadow);
  transition: all 0.2s;
  cursor: pointer;
  text-decoration: none;
}

.quick-nav-card:hover {
  transform: translateY(-2px);
  box-shadow: var(--shadow-hover);
}

.quick-nav-icon {
  font-size: 22px;
}

.quick-nav-card strong {
  font-size: 15px;
  color: var(--text);
}

.quick-nav-card small {
  font-size: 12px;
  color: var(--text-tertiary);
}

/* ── Want to Watch ── */
.want-section {
  margin-bottom: 24px;
}

.want-list {
  display: grid;
  grid-template-columns: repeat(auto-fill, minmax(180px, 1fr));
  gap: 10px;
}

.want-item {
  display: flex;
  gap: 10px;
  align-items: center;
  padding: 10px 12px;
  border: 1px solid var(--border);
  border-radius: var(--radius);
  background: var(--card);
  cursor: pointer;
  transition: all 0.2s;
}

.want-item:hover {
  border-color: var(--primary-light);
  box-shadow: var(--shadow);
}

.want-cover {
  width: 36px;
  height: 48px;
  border-radius: 6px;
  overflow: hidden;
  background: var(--border);
  flex-shrink: 0;
  display: grid;
  place-items: center;
  font-size: 16px;
  font-weight: 700;
  color: var(--text-tertiary);
}

.want-cover img {
  width: 100%;
  height: 100%;
  object-fit: cover;
}

.want-info {
  min-width: 0;
}

.want-info strong {
  display: block;
  font-size: 14px;
  color: var(--text);
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.want-info span {
  font-size: 12px;
  color: var(--text-tertiary);
}

/* ── Companions ── */
.companions-section {
  margin-bottom: 32px;
}

.companion-list {
  display: grid;
  gap: 10px;
  background: var(--card);
  border: 1px solid var(--border);
  border-radius: var(--radius-lg);
  padding: 20px;
  box-shadow: var(--shadow);
}

.companion-row {
  display: flex;
  align-items: center;
  gap: 10px;
}

.companion-rank {
  width: 20px;
  text-align: right;
  font-size: 12px;
  font-weight: 600;
  color: var(--text-tertiary);
}

.companion-cover {
  width: 30px;
  height: 40px;
  border-radius: 4px;
  overflow: hidden;
  background: var(--border);
  flex-shrink: 0;
  display: grid;
  place-items: center;
  font-size: 14px;
  font-weight: 700;
  color: var(--text-tertiary);
}

.companion-cover img {
  width: 100%;
  height: 100%;
  object-fit: cover;
}

.companion-info {
  min-width: 0;
  flex: 0 0 150px;
}

.companion-title {
  display: block;
  font-size: 14px;
  font-weight: 500;
  color: var(--text);
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.companion-time {
  font-size: 12px;
  color: var(--text-tertiary);
}

.companion-bar-wrapper {
  flex: 1;
  height: 6px;
  border-radius: 999px;
  background: var(--border-light);
  overflow: hidden;
}

.companion-bar {
  display: block;
  height: 100%;
  border-radius: inherit;
  background: linear-gradient(90deg, var(--primary), #8FAB7A);
  transition: width 0.6s ease;
}

/* ── Random Memory ── */
.memory-card {
  padding: 24px;
  margin-bottom: 28px;
  border: 1px solid var(--border);
  border-radius: var(--radius-lg);
  background: var(--card);
  box-shadow: var(--shadow);
  cursor: pointer;
  transition: all 0.2s;
}

.memory-card:hover {
  transform: translateY(-2px);
  box-shadow: var(--shadow-hover);
}

.memory-content {
  display: flex;
  gap: 16px;
  align-items: center;
}

.memory-cover {
  width: 60px;
  height: 80px;
  border-radius: 8px;
  overflow: hidden;
  background: var(--border);
  flex-shrink: 0;
}

.memory-cover img {
  width: 100%;
  height: 100%;
  object-fit: cover;
}

.memory-info strong {
  display: block;
  font-size: 17px;
  color: var(--text);
  margin-bottom: 4px;
}

.memory-time {
  font-size: 13px;
  color: var(--text-tertiary);
}

.memory-notes {
  margin: 6px 0 0;
  font-size: 14px;
  color: var(--text-secondary);
  font-style: italic;
}

/* ── Content Grid ── */
.content-grid {
  display: grid;
  grid-template-columns: minmax(280px, 1fr) minmax(400px, 1.4fr);
  gap: 28px;
  margin-bottom: 32px;
}

/* ── Celebration Modal ── */
.modal-overlay {
  position: fixed;
  inset: 0;
  z-index: 1000;
  background: rgba(0, 0, 0, 0.4);
  display: grid;
  place-items: center;
  animation: fadeIn 0.2s ease;
}

@keyframes fadeIn {
  from {
    opacity: 0;
  }

  to {
    opacity: 1;
  }
}

.modal-card {
  background: var(--card);
  border-radius: var(--radius-lg);
  padding: 36px 32px 28px;
  max-width: 380px;
  width: 90%;
  text-align: center;
  box-shadow: 0 16px 48px rgba(0, 0, 0, 0.15);
  animation: scaleIn 0.3s ease;
}

@keyframes scaleIn {
  from {
    transform: scale(0.92);
    opacity: 0;
  }

  to {
    transform: scale(1);
    opacity: 1;
  }
}

.modal-emoji {
  font-size: 48px;
  margin-bottom: 12px;
}

.modal-card h2 {
  font-size: 22px;
  margin-bottom: 6px;
}

.modal-title {
  font-size: 18px;
  color: var(--text-secondary);
  margin-bottom: 4px;
}

.modal-stats {
  font-size: 13px;
  color: var(--text-tertiary);
  margin-bottom: 20px;
}

.modal-note-field {
  display: grid;
  gap: 8px;
}

.modal-note-field textarea {
  width: 100%;
  padding: 12px;
  border: 1px solid var(--border);
  border-radius: var(--radius);
  color: var(--text);
  background: var(--bg);
  resize: vertical;
  line-height: 1.6;
}

.completion-copy {
  margin: 16px 0;
  color: var(--text-secondary);
  line-height: 1.7;
}

.modal-actions {
  display: flex;
  gap: 8px;
  margin-top: 16px;
}

.modal-actions button {
  flex: 1;
  margin-top: 0;
}

@media (max-width: 1024px) {
  .summary-grid {
    grid-template-columns: repeat(2, 1fr);
  }

  .content-grid {
    grid-template-columns: 1fr;
  }

  .want-list {
    grid-template-columns: repeat(auto-fill, minmax(150px, 1fr));
  }
}

@media (max-width: 720px) {
  .hero-section {
    padding: 24px 20px;
    flex-direction: column;
    align-items: flex-start;
  }

  .summary-grid {
    grid-template-columns: 1fr 1fr;
  }

  .quick-nav {
    grid-template-columns: 1fr;
  }
}
</style>
