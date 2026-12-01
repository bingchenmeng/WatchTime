<script setup>
import { apiFetch } from "../api"
import { computed, onUnmounted, ref, watch } from 'vue'

const props = defineProps({
  mediaItems: { type: Array, required: true },
  activeSessionId: { type: Number, default: null },
  startTime: { type: String, default: null },
  saving: { type: Boolean, default: false },
})

const emit = defineEmits(['start', 'end'])

const searchInput = ref('')
const selectedMediaId = ref(null)
const selectedTitle = ref('')
const dropdownOpen = ref(false)
const episode = ref('')
const lastEpisode = ref(null)
const remark = ref('')
const now = ref(Date.now())
let timerInterval = null

async function fetchLastEpisode(mediaId) {
  try {
    const res = await apiFetch(`/api/media/${mediaId}/last-episode`)
    if (!res.ok) return
    const data = await res.json()
    if (data.episode != null) {
      lastEpisode.value = data.episode
      episode.value = String(data.episode + 1)
    }
  } catch {}
}

const liveSeconds = computed(() => {
  if (!props.startTime) return 0
  const start = new Date(props.startTime.replace(' ', 'T') + 'Z').getTime()
  if (isNaN(start)) return 0
  return Math.max(0, Math.floor((now.value - start) / 1000))
})

const timeDisplay = computed(() => {
  const total = liveSeconds.value
  const h = Math.floor(total / 3600)
  const m = Math.floor((total % 3600) / 60)
  const s = total % 60
  return `${String(h).padStart(2, '0')}:${String(m).padStart(2, '0')}:${String(s).padStart(2, '0')}`
})

watch(() => props.activeSessionId, (val) => {
  if (timerInterval) { clearInterval(timerInterval); timerInterval = null }
  if (val) {
    now.value = Date.now()
    timerInterval = setInterval(() => { now.value = Date.now() }, 1000)
  }
})

onUnmounted(() => { if (timerInterval) clearInterval(timerInterval) })

const filteredItems = computed(() => {
  const kw = searchInput.value.trim().toLowerCase()
  if (!kw) return props.mediaItems
  return props.mediaItems.filter((item) =>
    item.title.toLowerCase().includes(kw)
  )
})

function selectItem(item) {
  searchInput.value = item.title
  selectedTitle.value = item.title
  selectedMediaId.value = item.id
  dropdownOpen.value = false
  lastEpisode.value = null
  episode.value = ''
  fetchLastEpisode(item.id)
}

function openDropdown() {
  if (!props.activeSessionId) dropdownOpen.value = true
}

function close() {
  setTimeout(() => { dropdownOpen.value = false }, 150)
}

function start() {
  if (!selectedMediaId.value) return
  emit('start', selectedMediaId.value, Number(episode.value) || 0)
}

function end() {
  if (!props.activeSessionId) return
  emit('end', props.activeSessionId, Number(episode.value) || 0, remark.value)
}
</script>

<template>
  <article class="panel form-panel">
    <div class="panel-heading">
      <span class="section-number">01</span>
      <div>
        <h2>记录观看</h2>
        <p class="panel-description">提交后，记录会立即写入并同步到下方历史。</p>
      </div>
    </div>

    <!-- 实时计时器 -->
    <div v-if="activeSessionId" class="live-timer">
      <span class="timer-dot"></span>
      <span class="timer-label">观看中</span>
      <span class="timer-value">{{ timeDisplay }}</span>
    </div>

    <label>剧单
      <div class="search-select">
        <input
          :value="searchInput"
          @input="searchInput = $event.target.value; dropdownOpen = true"
          @focus="openDropdown"
          @blur="close"
          placeholder="搜索或选择一部剧…"
          class="search-select-input"
          :disabled="!!activeSessionId"
        />
        <button type="button" class="search-select-toggle" @click="openDropdown" :disabled="!!activeSessionId">
          {{ dropdownOpen ? '▲' : '▼' }}
        </button>
        <ul v-if="dropdownOpen" class="search-select-dropdown">
          <li v-if="!filteredItems.length" class="search-select-empty">无匹配结果</li>
          <li
            v-for="item in filteredItems"
            :key="item.id"
            class="search-select-option"
            :class="{ active: selectedTitle === item.title }"
            @mousedown.prevent="selectItem(item)"
          >
            <span class="option-type">{{ item.type }}</span>
            <span class="option-title">{{ item.title }}</span>
          </li>
        </ul>
      </div>
    </label>

    <label>集数
      <div class="episode-with-hint">
        <input v-model="episode" type="number" min="1" placeholder="可选" />
        <span v-if="lastEpisode != null && !activeSessionId" class="episode-hint">
          上次看到第 {{ lastEpisode }} 集
        </span>
      </div>
    </label>
    <label v-if="activeSessionId">备注<textarea v-model="remark" placeholder="可选"></textarea></label>
    <button v-if="!activeSessionId" class="primary-button" :disabled="saving || !selectedMediaId" @click="start">
      {{ saving ? '开始中…' : '开始观看' }}
    </button>
    <button v-else class="primary-button" :disabled="saving" @click="end">
      {{ saving ? '保存中…' : '结束观看' }}
    </button>
  </article>
</template>

<style scoped>
.panel-heading { display: flex; align-items: flex-start; gap: 12px; }
.section-number { color: var(--primary); font-size: 12px; font-weight: 800; letter-spacing: 0.1em; }
.panel-heading h2 { margin-top: -4px; }

.live-timer {
  display: flex;
  align-items: center;
  gap: 10px;
  padding: 14px 16px;
  margin-bottom: 14px;
  border-radius: 12px;
  background: linear-gradient(135deg, var(--primary), var(--primary-hover));
  color: #fff;
  font-size: 15px;
}

.timer-dot {
  width: 10px; height: 10px;
  border-radius: 50%;
  background: var(--primary);
  animation: pulse 1.5s ease-in-out infinite;
}

@keyframes pulse {
  0%, 100% { opacity: 1; transform: scale(1); }
  50% { opacity: 0.5; transform: scale(1.3); }
}

.timer-label {
  font-weight: 600;
  letter-spacing: 0.05em;
}

.timer-value {
  margin-left: auto;
  font-size: 18px;
  font-weight: 800;
  font-variant-numeric: tabular-nums;
}

.episode-with-hint { display: flex; align-items: center; gap: 10px; }
.episode-with-hint input { flex: 1; }
.episode-hint { color: var(--text-tertiary); font-size: 12px; white-space: nowrap; }
.search-select { position: relative; display: flex; align-items: center; }
.search-select-input {
  flex: 1; width: 100%; padding: 10px 38px 10px 12px;
  border: 1px solid var(--border); border-radius: 10px;
  background: var(--card); color: var(--text-primary);
  font-size: 14px; outline: none; transition: border-color 0.2s;
}
.search-select-input:focus { border-color: var(--primary); }
.search-select-input::placeholder { color: var(--text-tertiary); }
.search-select-toggle {
  position: absolute; right: 4px; padding: 6px 10px;
  border: none; background: transparent;
  color: var(--text-tertiary); font-size: 11px; cursor: pointer;
}
.search-select-dropdown {
  position: absolute; top: 100%; left: 0; right: 0; z-index: 50;
  max-height: 260px; overflow-y: auto; margin-top: 4px; padding: 6px 0;
  border: 1px solid var(--border); border-radius: 10px;
  background: var(--card); box-shadow: 0 8px 24px rgba(0,0,0,0.1);
  list-style: none;
}
.search-select-option {
  display: flex; align-items: center; gap: 8px;
  padding: 8px 12px; cursor: pointer; transition: background 0.15s;
}
.search-select-option:hover, .search-select-option.active { background: var(--primary-light); }
.option-type {
  flex-shrink: 0; padding: 2px 6px; border-radius: 4px;
  background: #e8edf4; color: var(--text-secondary); font-size: 11px;
}
.option-title { color: var(--text-primary); font-size: 14px; }
.search-select-empty { padding: 12px; color: var(--text-tertiary); text-align: center; font-size: 13px; }
</style>
