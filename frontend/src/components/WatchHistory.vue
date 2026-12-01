<script setup>
import { computed, ref } from 'vue'

const props = defineProps({
  records: { type: Array, required: true },
  loading: { type: Boolean, default: false },
  errorMessage: { type: String, default: '' },
  successMessage: { type: String, default: '' },
})

const emit = defineEmits(['refresh'])

const searchKeyword = ref('')
const filteredRecords = computed(() => {
  const keyword = searchKeyword.value.trim().toLowerCase()
  return keyword ? props.records.filter(record => (record.title || '').toLowerCase().includes(keyword)) : props.records
})
const hasRecords = computed(() => filteredRecords.value.length > 0)

function formatTime(value) {
  if (!value) return '未知时间'
  const date = new Date(value.replace(' ', 'T') + 'Z')
  return Number.isNaN(date.getTime()) ? value : date.toLocaleString('zh-CN')
}

function formatEpisodes(record) {
  const from = Number(record.episodeFrom) || 0
  const to = Number(record.episodeTo) || 0
  if (!from && !to) return ''
  if (from && to && from !== to) return `第 ${from}-${to} 集`
  return `第 ${from || to} 集`
}
</script>

<template>
  <article class="panel history-panel">
    <div class="history-heading">
      <div>
        <h2>最近发生的故事</h2>
        <p class="panel-description">最近记录</p>
      </div>
      <div class="history-tools"><input v-model="searchKeyword" class="history-search" type="search" placeholder="寻找一部作品…"><button class="secondary-button" :disabled="loading" @click="emit('refresh')">
        {{ loading ? '加载中…' : '刷新' }}
      </button></div>
    </div>
    <div v-if="!hasRecords && !loading" class="empty-state">
      <span class="empty-icon">📺</span>
      <strong>还没有任何观看记录</strong>
      <span>先记录一部作品，时间会慢慢留下痕迹。</span>
    </div>
    <ul v-else class="record-list">
      <li v-for="record in filteredRecords" :key="record.id" class="record-item">
        <span class="show-badge">媒体</span>
        <div>
          <strong>{{ record.title }}</strong>
          <small>{{ formatTime(record.startTime) }} · {{ record.duration || 0 }} 分钟
            <span v-if="formatEpisodes(record)"> · {{ formatEpisodes(record) }}</span>
          </small>
        </div>
      </li>
    </ul>
  </article>
</template>

<style scoped>
.history-tools{display:flex;gap:8px;align-items:center}.history-search{width:180px;padding:8px 10px;border:1px solid var(--border);border-radius:8px;color:var(--text);background:var(--bg)}
.record-list { max-height: 390px; overflow: auto; }
.record-item { min-height: 68px; }
.record-item strong { color: var(--text-primary); font-size: 15px; }
.empty-state { display: grid; align-content: center; justify-items: center; gap: 8px; min-height: 170px; }
.empty-state strong { color: var(--text-secondary); font-size: 15px; }
.empty-state span:last-child { color: var(--text-tertiary); font-size: 13px; }
.empty-icon { font-size: 28px; }
</style>
