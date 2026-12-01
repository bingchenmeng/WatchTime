<script setup>
import { apiFetch } from "../api"
import { computed, ref } from 'vue'
import ThemeCard from './theme/ThemeCard.vue'
import ThemeButton from './theme/ThemeButton.vue'

const props = defineProps({
  mediaItems: { type: Array, required: true },
  loading: { type: Boolean, default: false },
  editingMediaId: { type: Number, default: null },
  editMedia: { type: Object, default: () => ({}) },
  saving: { type: Boolean, default: false },
})

const emit = defineEmits(['refresh', 'edit', 'save', 'cancel-edit', 'add-new'])

const searchKeyword = ref('')
const expandedTypes = ref(new Set())
const showAddForm = ref(false)
const fillLoading = ref(false)
const fillError = ref('')
const showEnglishTitle = ref(false)
const newMedia = ref({ title: '', englishTitle: '', type: '其他', totalEpisodes: '', episodeDuration: '', cover: '', description: '' })

// ── Sort & View Toggle ──
const sortBy = ref('title')
const sortOptions = [
  { key: 'title', label: '名称' },
  { key: 'createdAt', label: '添加时间' },
  { key: 'totalDuration', label: '陪伴时长' },
  { key: 'status', label: '状态' },
]
const viewMode = ref('grid') // 'grid' or 'compact'

const statusTabs = [
  { key: 'all', label: '全部' },
  { key: 'watching', label: '正在观看' },
  { key: 'completed', label: '已完成' },
  { key: 'want_to_watch', label: '想看' },
]
const activeStatus = ref('all')

const mediaCount = computed(() => props.mediaItems.length)

const statusFiltered = computed(() => {
  if (activeStatus.value === 'all') return props.mediaItems
  return props.mediaItems.filter((item) => item.status === activeStatus.value)
})

const sortedFiltered = computed(() => {
  const kw = searchKeyword.value.trim().toLowerCase()
  const filtered = kw
    ? statusFiltered.value.filter((item) => item.title.toLowerCase().includes(kw))
    : statusFiltered.value
  const sorted = [...filtered]
  const key = sortBy.value
  if (key === 'title') sorted.sort((a, b) => a.title.localeCompare(b.title, 'zh'))
  else if (key === 'createdAt') sorted.sort((a, b) => (a.createdAt || '').localeCompare(b.createdAt || ''))
  else if (key === 'totalDuration') sorted.sort((a, b) => (b.totalDuration || 0) - (a.totalDuration || 0))
  else if (key === 'status') {
    const order = { 'watching': 0, 'completed': 1, 'want_to_watch': 2 }
    sorted.sort((a, b) => (order[a.status] ?? 9) - (order[b.status] ?? 9))
  }
  return sorted
})

const mediaByType = computed(() => {
  return sortedFiltered.value.reduce((groups, item) => {
    ;(groups[item.type] ||= []).push(item)
    return groups
  }, {})
})

const filteredCount = computed(() =>
  Object.values(mediaByType.value).reduce((s, arr) => s + arr.length, 0)
)

const statusCounts = computed(() => {
  const counts = { all: props.mediaItems.length, watching: 0, completed: 0, want_to_watch: 0 }
  props.mediaItems.forEach((item) => { if (counts[item.status] !== undefined) counts[item.status]++ })
  return counts
})

function toggleType(type) {
  if (expandedTypes.value.has(type)) expandedTypes.value.delete(type)
  else expandedTypes.value.add(type)
  expandedTypes.value = new Set(expandedTypes.value)
}

async function autoFill() {
  const title = newMedia.value.title.trim()
  if (!title) return
  fillLoading.value = true
  fillError.value = ''
  const params = new URLSearchParams({ title })
  if (newMedia.value.englishTitle.trim()) {
    params.set('englishTitle', newMedia.value.englishTitle.trim())
  }
  try {
    const res = await apiFetch(`/api/media/auto-fill?${params}`)
    const data = await res.json()
    if (!res.ok) throw new Error(data.message || '搜索失败')
    if (data.totalEpisodes != null) newMedia.value.totalEpisodes = String(data.totalEpisodes)
    if (data.episodeDuration != null) newMedia.value.episodeDuration = String(data.episodeDuration)
    if (data.totalEpisodes == null && data.episodeDuration == null) {
      fillError.value = '未找到该剧信息，试试填写英文名'
    }
  } catch (e) {
    fillError.value = e.message || '网络错误'
  } finally {
    fillLoading.value = false
  }
}

function openMediaSearch(title) {
  const query = encodeURIComponent(`site:fofoys.com ${title}`)
  window.open(`https://www.google.com/search?q=${query}`, '_blank', 'noopener,noreferrer')
}

function addMedia() {
  if (!newMedia.value.title.trim()) return
  emit('add-new', { ...newMedia.value })
  showAddForm.value = false
  newMedia.value = { title: '', type: '其他', totalEpisodes: '', episodeDuration: '', description: '' }
}

const empty = computed(() => props.mediaItems.length === 0 && !props.loading)
</script>

<template>
  <section class="panel library-panel">
    <div class="history-heading">
      <div>
        <p class="eyebrow">WORKS</p><h2>作品</h2>
        <p class="panel-description">{{ mediaCount }} 个媒体条目</p>
      </div>
      <div class="library-actions">
        <ThemeButton variant="spell" @click="showAddForm = !showAddForm">
          {{ showAddForm ? '取消' : '+ 新增剧集' }}
        </ThemeButton>
        <ThemeButton variant="primary" :disabled="loading" @click="emit('refresh')">
          {{ loading ? '加载中…' : '刷新' }}
        </ThemeButton>
      </div>
    </div>

    <!-- 新增表单 -->
    <form v-if="showAddForm" class="add-form" @submit.prevent="addMedia">
      <div class="add-form-fields">
        <label>标题
        <div class="title-with-fill">
          <input v-model="newMedia.title" placeholder="必填" required />
          <button type="button" class="fill-button" :disabled="fillLoading || !newMedia.title.trim()"
            @click="autoFill" :title="fillLoading ? '搜索中…' : '智能搜索剧集信息'">
            {{ fillLoading ? '⋯' : '🔍' }}
          </button>
        </div>
      </label>
      <label>
        英文名 <span class="field-hint">（可选，中文剧名搜索不到时填写）</span>
        <input v-model="newMedia.englishTitle" placeholder="如：Naruto" />
      </label>
      <label>类型 <input v-model="newMedia.type" placeholder="如：日漫、韩剧" /></label>
      <label>总集数 <input v-model="newMedia.totalEpisodes" type="number" min="0" placeholder="可选" /></label>
      <label>单集时长(分) <input v-model="newMedia.episodeDuration" type="number" min="0" placeholder="可选" /></label>
      <label>封面图片链接 <input v-model="newMedia.cover" placeholder="可选，贴一张海报链接" /></label>
      <label>观影感受 <textarea v-model="newMedia.description" placeholder="记录你对这部作品的整体感受"></textarea></label>
      <p v-if="fillError" class="fill-error">{{ fillError }}</p>
      </div>
      <button class="primary-button" type="submit" :disabled="!newMedia.title.trim()">保存</button>
    </form>

    <!-- 状态筛选标签 -->
    <div class="status-tabs">
      <button
        v-for="tab in statusTabs"
        :key="tab.key"
        class="status-tab"
        :class="{ active: activeStatus === tab.key }"
        @click="activeStatus = tab.key"
      >
        {{ tab.label }}
        <span class="status-count">{{ statusCounts[tab.key] }}</span>
      </button>
    </div>

    <div class="media-controls">
      <div class="media-search">
        <input v-model="searchKeyword" type="search" placeholder="搜索剧名… 如：夏目" class="search-input" />
        <span v-if="searchKeyword" class="search-count">找到 {{ filteredCount }} 部</span>
      </div>
      <div class="media-controls-right">
        <select v-model="sortBy" class="sort-select">
          <option v-for="opt in sortOptions" :key="opt.key" :value="opt.key">{{ opt.label }}</option>
        </select>
        <div class="view-toggle">
          <button
            class="view-btn"
            :class="{ active: viewMode === 'grid' }"
            @click="viewMode = 'grid'"
            title="卡片视图"
          >▦</button>
          <button
            class="view-btn"
            :class="{ active: viewMode === 'compact' }"
            @click="viewMode = 'compact'"
            title="列表视图"
          >☰</button>
        </div>
      </div>
    </div>

    <div v-if="empty" class="empty-state">
      <span class="empty-icon">📺</span>
      <strong>作品还在等你记录</strong>
      <span>点击上方「+ 新增剧集」添加你的第一部作品。</span>
    </div>

    <div v-for="(items, type) in mediaByType" :key="type" class="media-group">
      <h3 class="media-type-heading" :class="{ collapsed: !expandedTypes.has(type) }" @click="toggleType(type)">
        <span class="collapse-arrow">{{ expandedTypes.has(type) ? '▼' : '▶' }}</span>
        {{ type }} <span>{{ items.length }}</span>
      </h3>
      <template v-if="expandedTypes.has(type)">
        <!-- Grid View -->
        <div v-if="viewMode === 'grid'" class="media-grid">
          <template v-for="item in items" :key="item.id">
            <form v-if="editingMediaId === item.id" class="edit-card" @submit.prevent="emit('save')" @click.stop>
              <label>标题<input v-model="editMedia.title" required /></label>
              <label>类型<input v-model="editMedia.type" /></label>
              <label>集数<input v-model="editMedia.totalEpisodes" type="number" min="0" /></label>
              <label>时长<input v-model="editMedia.episodeDuration" type="number" min="0" /></label>
              <label>状态<select v-model="editMedia.status">
                  <option value="want_to_watch">想看</option>
                  <option value="watching">观看中</option>
                  <option value="completed">已完成</option>
                </select></label>
              <label>封面<input v-model="editMedia.cover" /></label>
              <label class="edit-feeling-field">观影感受<textarea v-model="editMedia.description" rows="5" placeholder="记录你对这部作品的整体感受、记忆和评价"></textarea></label>
              <div class="edit-actions">
                <button class="primary-button" type="submit" :disabled="saving">保存</button>
                <button class="secondary-button" type="button" @click="emit('cancel-edit')">取消</button>
              </div>
            </form>
            <ThemeCard v-else variant="media" class="media-card" @click="$router.push(`/media/${item.id}`)">
              <div class="media-card-cover">
                <img v-if="item.cover" :src="item.cover" :alt="item.title"
                  @error="$event.target.style.display='none'" />
                <div class="media-card-overlay">
                  <span class="media-overlay-title">{{ item.title }}</span>
                  <span class="media-overlay-meta">{{ item.totalEpisodes ? `${item.totalEpisodes} 集` : '—' }}</span>
                  <span v-if="item.description || item.notes" class="media-overlay-notes">📝 {{ item.description || item.notes }}</span>
                </div>
                <span v-if="!item.cover">{{ item.title.slice(0, 1) }}</span>
              </div>
              <span class="media-card-badge" :class="item.status">
                {{ item.status === 'completed' ? '已看' : item.status === 'watching' ? '在看' : '想看' }}
              </span>
              <div class="media-card-body">
                <span class="media-title">{{ item.title }}</span>
                <span class="media-meta">{{ item.totalEpisodes ? `${item.totalEpisodes} 集` : item.episodeDuration ? `${item.episodeDuration}分` : '—' }}</span>
              </div>
            </ThemeCard>
          </template>
        </div>
        <!-- Compact List View -->
        <div v-else class="compact-list">
          <template v-for="item in items" :key="item.id">
            <form v-if="editingMediaId === item.id" class="edit-card" @submit.prevent="emit('save')" @click.stop>
              <label>标题<input v-model="editMedia.title" required /></label>
              <label>类型<input v-model="editMedia.type" /></label>
              <label>集数<input v-model="editMedia.totalEpisodes" type="number" min="0" /></label>
              <label>时长<input v-model="editMedia.episodeDuration" type="number" min="0" /></label>
              <label>状态<select v-model="editMedia.status">
                  <option value="want_to_watch">想看</option>
                  <option value="watching">观看中</option>
                  <option value="completed">已完成</option>
                </select></label>
              <label>封面<input v-model="editMedia.cover" /></label>
              <div class="edit-actions">
                <button class="primary-button" type="submit" :disabled="saving">保存</button>
                <button class="secondary-button" type="button" @click="emit('cancel-edit')">取消</button>
              </div>
            </form>
            <RouterLink v-else :to="`/media/${item.id}`" class="compact-item">
              <div class="compact-cover">
                <img v-if="item.cover" :src="item.cover" :alt="item.title" @error="$event.target.style.display='none'" />
                <span v-else>{{ item.title.slice(0, 1) }}</span>
              </div>
              <div class="compact-info">
                <span class="compact-title">{{ item.title }}</span>
                <span class="compact-meta">
                  <span class="compact-type">{{ item.type || '未分类' }}</span>
                  <span v-if="item.totalEpisodes">{{ item.totalEpisodes }} 集</span>
                  <span v-if="item.totalDuration">· {{ Math.floor(item.totalDuration / 60) }}h</span>
                </span>
              </div>
              <span class="media-card-badge" :class="item.status">
                {{ item.status === 'completed' ? '已看' : item.status === 'watching' ? '在看' : '想看' }}
              </span>
            </RouterLink>
          </template>
        </div>
      </template>
    </div>
  </section>
</template>

<style scoped>
.library-actions { display: flex; gap: 8px; align-items: center; }

.add-form {
  padding: 20px;
  margin: 16px 0;
  border: 1px dashed var(--primary);
  border-radius: 12px;
  background: var(--primary-light);
}

.add-form-fields {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 16px;
  margin-bottom: 16px;
}

.add-form-fields label {
  display: flex;
  flex-direction: column;
  gap: 6px;
  font-size: 13px;
  color: var(--text-secondary);
}

.add-form-fields label:nth-child(6) {
  grid-column: 1 / -1;
}

.add-form-fields input,
.add-form-fields textarea {
  padding: 8px 10px;
  border: 1px solid var(--border);
  border-radius: 8px;
  font-size: 14px;
  outline: none;
}

.add-form-fields textarea {
  min-height: 60px;
  resize: vertical;
}

.title-with-fill {
  display: flex;
  gap: 6px;
}
.title-with-fill input {
  flex: 1;
}

.fill-button {
  display: flex;
  align-items: center;
  justify-content: center;
  width: 36px;
  height: 36px;
  border: 1px solid var(--border);
  border-radius: 8px;
  background: var(--card);
  cursor: pointer;
  font-size: 16px;
  transition: all 0.2s;
  flex-shrink: 0;
}
.fill-button:hover:not(:disabled) {
  border-color: var(--primary);
  background: var(--primary-light);
}
.fill-button:disabled {
  opacity: 0.4;
  cursor: not-allowed;
}

.field-hint {
  font-weight: 400;
  color: var(--text-tertiary);
  font-size: 12px;
}

.fill-error {
  grid-column: 1 / -1;
  margin: 0;
  color: var(--danger);
  font-size: 13px;
}

.status-tabs {
  display: flex;
  gap: 8px;
  margin: 16px 0 12px;
  flex-wrap: wrap;
}
.status-tab {
  display: flex;
  align-items: center;
  gap: 6px;
  padding: 8px 16px;
  border: 1px solid var(--border);
  border-radius: 999px;
  background: var(--card);
  color: var(--text-secondary);
  font-size: 14px;
  cursor: pointer;
  transition: all 0.2s;
  white-space: nowrap;
}
.status-tab:hover {
  border-color: var(--primary);
  color: var(--primary);
}
.status-tab.active {
  background: var(--primary);
  color: #fff;
}
.search-count { color: var(--text-tertiary); font-size: 13px; white-space: nowrap; }

/* ── Media Controls Bar ── */
.media-controls {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 12px;
  margin: 16px 0;
}
.media-search {
  flex: 1;
  display: flex;
  align-items: center;
  gap: 8px;
}
.media-controls-right {
  display: flex;
  align-items: center;
  gap: 8px;
  flex-shrink: 0;
}
.sort-select {
  padding: 7px 10px;
  border: 1px solid var(--border);
  border-radius: 8px;
  background: var(--card);
  color: var(--text-secondary);
  font-size: 13px;
  outline: none;
  cursor: pointer;
}
.sort-select:focus { border-color: var(--primary); }
.view-toggle {
  display: flex;
  border: 1px solid var(--border);
  border-radius: 8px;
  overflow: hidden;
}
.view-btn {
  display: flex;
  align-items: center;
  justify-content: center;
  width: 32px;
  height: 32px;
  border: none;
  background: var(--card);
  color: var(--text-tertiary);
  font-size: 16px;
  cursor: pointer;
  padding: 0;
  transition: all 0.15s;
}
.view-btn.active {
  background: var(--primary-light);
  color: var(--primary);
}
.view-btn:hover:not(.active) { color: var(--text-secondary); }

/* ── Compact List View ── */
.compact-list {
  display: grid;
  gap: 6px;
}
.compact-item {
  display: flex;
  align-items: center;
  gap: 12px;
  padding: 10px 14px;
  border: 1px solid var(--border);
  border-radius: 10px;
  background: var(--card);
  text-decoration: none;
  transition: all 0.2s;
}
.compact-item:hover {
  border-color: var(--primary-light);
  box-shadow: var(--shadow);
}
.compact-cover {
  width: 32px;
  height: 44px;
  border-radius: 5px;
  overflow: hidden;
  background: var(--border);
  flex-shrink: 0;
  display: grid;
  place-items: center;
  font-size: 14px;
  font-weight: 700;
  color: var(--text-tertiary);
}
.compact-cover img { width: 100%; height: 100%; object-fit: cover; }
.compact-info {
  flex: 1;
  min-width: 0;
  display: grid;
  gap: 2px;
}
.compact-title {
  font-size: 14px;
  font-weight: 500;
  color: var(--text);
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}
.compact-meta {
  font-size: 12px;
  color: var(--text-tertiary);
  display: flex;
  gap: 6px;
}
.compact-type {
  color: var(--text-secondary);
}

/* 编辑卡片（全宽） */
.edit-card {
  grid-column: 1 / -1;
  padding: 16px;
  border: 1px dashed var(--primary);
  border-radius: var(--radius-lg);
  background: #FAFAF7;
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 10px;
}
.edit-card label { margin-top: 0; }
.edit-card label:last-of-type { grid-column: 1 / -1; }
.edit-actions {
  grid-column: 1 / -1;
  display: flex;
  gap: 8px;
  margin-top: 8px;
}
.edit-actions button { flex: 1; margin-top: 0; width: auto; }

/* ── Card Hover Overlay ── */
.media-card-cover { position: relative; }
.media-card-overlay {
  position: absolute; inset: 0;
  display: flex; flex-direction: column;
  justify-content: flex-end; gap: 4px;
  padding: 16px 14px;
  background: linear-gradient(to top, rgba(0,0,0,0.75) 0%, rgba(0,0,0,0.1) 60%, transparent 100%);
  opacity: 0; transition: opacity 0.3s ease;
}
.media-card:hover .media-card-overlay { opacity: 1; }
.media-overlay-title {
  color: #fff; font-size: 16px; font-weight: 600;
  text-shadow: 0 1px 3px rgba(0,0,0,0.3);
}
.media-overlay-meta { color: rgba(255,255,255,0.7); font-size: 12px; }
.media-overlay-notes { color: rgba(255,255,255,0.8); font-size: 12px; font-style: italic; }
.media-card-badge.watching { background: rgba(92,124,90,0.9); color: #fff; }
.media-card-badge.completed { background: rgba(92,124,90,0.9); color: #fff; }
.media-card-badge.want_to_watch { background: rgba(255,252,247,0.9); color: var(--text-secondary); }
</style>
