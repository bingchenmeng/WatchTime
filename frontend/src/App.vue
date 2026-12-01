<script setup>
import { computed, onMounted, ref, provide } from 'vue'
import { useRoute, useRouter } from 'vue-router'
import { apiFetch } from './api'
import NavBar from './components/NavBar.vue'
import ThemeBackground from './components/theme/ThemeBackground.vue'
import { getSavedThemeId, applyTheme } from './theme/theme-manager'

const route = useRoute()
const router = useRouter()
const currentThemeId = ref(getSavedThemeId())
const isHogwarts = computed(() => currentThemeId.value === 'hogwarts-archive')
function selectTheme(id) { currentThemeId.value = id; applyTheme(id) }
onMounted(() => { applyTheme(currentThemeId.value) })
provide('themeToggle',{currentThemeId,selectTheme})

// ── Global Search (Ctrl/Cmd+K) ──
const searchOpen = ref(false)
const searchQuery = ref('')
const searchResults = ref([])
const searchLoading = ref(false)
const searchError = ref('')

async function openSearch() {
  searchQuery.value = ''
  searchResults.value = []
  searchError.value = ''
  searchOpen.value = true
  searchLoading.value = true
  try {
    const res = await apiFetch('/api/media')
    const body = await res.json()
    if (res.ok) searchResults.value = Array.isArray(body) ? body : []
    else searchError.value = '加载作品失败'
  } catch { searchError.value = '网络错误' }
  finally { searchLoading.value = false }
  // Focus input after render
  setTimeout(() => {
    const input = document.querySelector('.global-search-input')
    if (input) input.focus()
  }, 50)
}

function closeSearch() { searchOpen.value = false }

function filteredResults() {
  const kw = searchQuery.value.trim().toLowerCase()
  if (!kw) return searchResults.value.slice(0, 20)
  return searchResults.value
    .filter(item => item.title.toLowerCase().includes(kw) || (item.type || '').toLowerCase().includes(kw))
    .slice(0, 30)
}

function goToMedia(id) {
  closeSearch()
  router.push(`/media/${id}`)
}

function handleKeydown(e) {
  if ((e.ctrlKey || e.metaKey) && e.key === 'k') {
    e.preventDefault()
    openSearch()
  }
  if (e.key === 'Escape' && searchOpen.value) {
    closeSearch()
  }
}

onMounted(() => {
  document.addEventListener('keydown', handleKeydown)
})
</script>
<template>
  <div class="desktop-shell" @keydown.escape="closeSearch">
    <ThemeBackground />
    <NavBar />
    <main class="workspace-shell main-stage">
      <div :class="isHogwarts ? 'theme-hogwarts hogwarts-scroll-shell' : 'normal-theme-shell'">
        <template v-if="isHogwarts">
          <div class="scroll-roll scroll-roll-top" aria-hidden="true"><span class="scroll-knob"></span><span class="scroll-shaft"></span><span class="scroll-knob"></span></div>
          <div class="parchment-content"><router-view v-slot="{ Component }"><transition name="fade" appear><component :is="Component" :key="route.fullPath" /></transition></router-view></div>
          <div class="scroll-roll scroll-roll-bottom" aria-hidden="true"><span class="scroll-knob"></span><span class="scroll-shaft"></span><span class="scroll-knob"></span></div>
        </template>
        <template v-else><router-view v-slot="{ Component }"><transition name="fade" appear><component :is="Component" :key="route.fullPath" /></transition></router-view></template>
      </div>
    </main>

    <!-- ── Global Search Modal ── -->
    <Teleport to="body">
      <div v-if="searchOpen" class="search-overlay" @click.self="closeSearch">
        <div class="search-modal" @click.stop>
          <div class="search-modal-header">
            <span class="search-icon">🔍</span>
            <input
              ref="searchInput"
              v-model="searchQuery"
              class="global-search-input"
              type="text"
              placeholder="搜索作品名称、类型…"
              @keydown.escape="closeSearch"
              @keydown.enter="filteredResults().length && goToMedia(filteredResults()[0].id)"
            />
            <kbd class="search-esc-hint">ESC</kbd>
          </div>
          <div class="search-modal-body">
            <div v-if="searchLoading" class="search-loading">加载中…</div>
            <div v-else-if="searchError" class="search-error">{{ searchError }}</div>
            <div v-else-if="filteredResults().length === 0" class="search-empty">
              <span v-if="searchQuery.trim()">没有找到「{{ searchQuery }}」</span>
              <span v-else>还没有作品，先去添加吧</span>
            </div>
            <div v-else class="search-results">
              <button
                v-for="item in filteredResults()"
                :key="item.id"
                class="search-result-item"
                @click="goToMedia(item.id)"
              >
                <div class="search-result-cover">
                  <img v-if="item.cover" :src="item.cover" :alt="item.title" @error="$event.target.style.display='none'" />
                  <span v-else>{{ item.title.slice(0, 1) }}</span>
                </div>
                <div class="search-result-info">
                  <span class="search-result-title">{{ item.title }}</span>
                  <span class="search-result-meta">
                    {{ item.type || '未分类' }}
                    <template v-if="item.totalEpisodes"> · {{ item.totalEpisodes }} 集</template>
                    <template v-if="item.totalDuration"> · {{ Math.floor(item.totalDuration / 60) }}h</template>
                  </span>
                </div>
                <span class="search-result-status" :class="item.status">
                  {{ item.status === 'completed' ? '已看' : item.status === 'watching' ? '在看' : '想看' }}
                </span>
              </button>
            </div>
          </div>
        </div>
      </div>
    </Teleport>
  </div>
</template>

<style scoped>
/* ── Global Search Styles ── */
.search-overlay {
  position: fixed;
  inset: 0;
  z-index: 2000;
  background: rgba(0, 0, 0, 0.35);
  display: grid;
  place-items: flex-start;
  padding-top: 12vh;
  animation: fadeIn 0.15s ease;
}
@keyframes fadeIn { from { opacity: 0; } to { opacity: 1; } }
.search-modal {
  width: min(600px, 92vw);
  max-height: 60vh;
  background: var(--card);
  border: 1px solid var(--border);
  border-radius: var(--radius-lg);
  box-shadow: 0 16px 48px rgba(0, 0, 0, 0.15);
  overflow: hidden;
  display: flex;
  flex-direction: column;
  animation: slideDown 0.2s ease;
}
@keyframes slideDown { from { transform: translateY(-12px); opacity: 0; } to { transform: translateY(0); opacity: 1; } }
.search-modal-header {
  display: flex;
  align-items: center;
  gap: 10px;
  padding: 14px 16px;
  border-bottom: 1px solid var(--border-light);
}
.search-icon { font-size: 18px; flex-shrink: 0; }
.global-search-input {
  flex: 1;
  border: none;
  outline: none;
  background: transparent;
  color: var(--text);
  font-size: 16px;
  padding: 4px 0;
}
.global-search-input::placeholder { color: var(--text-tertiary); }
.search-esc-hint {
  padding: 2px 8px;
  border: 1px solid var(--border);
  border-radius: 6px;
  color: var(--text-tertiary);
  font-size: 11px;
  flex-shrink: 0;
}
.search-modal-body {
  overflow-y: auto;
  max-height: 45vh;
}
.search-loading,
.search-error,
.search-empty {
  display: grid;
  place-items: center;
  padding: 32px 20px;
  color: var(--text-tertiary);
  font-size: 14px;
  text-align: center;
}
.search-results { padding: 6px; }
.search-result-item {
  display: flex;
  align-items: center;
  gap: 12px;
  width: 100%;
  padding: 10px 12px;
  border: none;
  border-radius: 10px;
  background: transparent;
  color: var(--text);
  cursor: pointer;
  text-align: left;
  transition: background 0.15s;
}
.search-result-item:hover,
.search-result-item:focus {
  background: var(--border-light);
  outline: none;
}
.search-result-cover {
  width: 36px;
  height: 48px;
  border-radius: 6px;
  overflow: hidden;
  background: var(--border);
  display: grid;
  place-items: center;
  font-size: 16px;
  font-weight: 700;
  color: var(--text-tertiary);
  flex-shrink: 0;
}
.search-result-cover img { width: 100%; height: 100%; object-fit: cover; }
.search-result-info {
  flex: 1;
  min-width: 0;
  display: grid;
  gap: 2px;
}
.search-result-title {
  font-size: 15px;
  font-weight: 500;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}
.search-result-meta {
  font-size: 12px;
  color: var(--text-tertiary);
}
.search-result-status {
  font-size: 11px;
  padding: 3px 8px;
  border-radius: 999px;
  background: var(--border-light);
  color: var(--text-secondary);
  flex-shrink: 0;
}
.search-result-status.watching,
.search-result-status.completed {
  background: var(--primary-light);
  color: var(--primary);
}
</style>
