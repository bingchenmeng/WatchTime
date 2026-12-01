<script setup>
import { inject, ref, onMounted } from 'vue'
import { apiFetch } from '../api'

const themeToggle = inject('themeToggle')
const showTools = ref(false), busy = ref(false), message = ref('')

// ── Tauri frameless window controls ──
const isTauri = ref(false)
const isMaximized = ref(false)

async function checkTauri() {
  try {
    const { getCurrentWindow } = await import('@tauri-apps/api/window')
    isTauri.value = true
    const appWindow = getCurrentWindow()
    isMaximized.value = await appWindow.isMaximized()
  } catch {
    isTauri.value = false
  }
}

async function minimize() {
  if (!isTauri.value) return
  const { getCurrentWindow } = await import('@tauri-apps/api/window')
  await getCurrentWindow().minimize()
}

async function toggleMaximize() {
  if (!isTauri.value) return
  const { getCurrentWindow } = await import('@tauri-apps/api/window')
  const appWindow = getCurrentWindow()
  const max = await appWindow.isMaximized()
  if (max) await appWindow.unmaximize()
  else await appWindow.maximize()
  isMaximized.value = !max
}

async function closeWindow() {
  if (!isTauri.value) return
  const { getCurrentWindow } = await import('@tauri-apps/api/window')
  await getCurrentWindow().close()
}

onMounted(checkTauri)

async function quitApp() {
  if (!confirm('确定退出 WatchTime 吗？')) return
  busy.value = true
  try { await apiFetch('/api/app/shutdown', { method: 'POST' }); message.value = '软件已退出' }
  catch { message.value = '退出请求已发送' }
  finally { busy.value = false }
}

// ── Quick theme toggle (wand) ──
function toggleTheme() {
  if (!themeToggle) return
  const id = themeToggle.currentThemeId.value
  themeToggle.selectTheme(id === 'hogwarts-archive' ? 'moss-forest' : 'hogwarts-archive')
}
</script>
<template>
  <aside class="desktop-sidebar">
    <!-- ── Custom Title Bar ── -->
    <div v-if="isTauri" class="title-bar" data-tauri-drag-region>
      <div class="title-bar-spacer"></div>
      <div class="title-bar-controls">
        <button class="title-btn" @click="minimize" title="最小化">─</button>
        <button class="title-btn" @click="toggleMaximize" title="最大化">☐</button>
        <button class="title-btn title-btn-close" @click="closeWindow" title="关闭">✕</button>
      </div>
    </div>

    <div class="sidebar-brand">
      <span class="brand-seal" aria-hidden="true">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.3" stroke-linejoin="round">
          <path d="M12 3.2l2.1 6.7 6.7 2.1-6.7 2.1-2.1 6.7-2.1-6.7-6.7-2.1 6.7-2.1z" fill="currentColor" stroke="none" opacity="0.55" />
          <path d="M12 5.2l1.7 5.1 5.1 1.7-5.1 1.7-1.7 5.1-1.7-5.1-5.1-1.7 5.1-1.7z" fill="none" />
        </svg>
      </span>
      <div class="brand-text">
        <strong>WATCHTIME</strong>
        <small>影 . 视 . 档 . 案 . 馆</small>
      </div>
    </div>
    <nav class="sidebar-nav">
      <p class="sidebar-label">典藏</p>
      <RouterLink to="/" class="sidebar-link" active-class="active" :class="{ active: $route.path === '/' }">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><path d="M12 6.5C10.6 5 8.6 4.4 5 4.4v14c3.6 0 5.6.6 7 2.1 1.4-1.5 3.4-2.1 7-2.1v-14c-3.6 0-5.6.6-7 2.1z" /><path d="M12 6.5v14" /></svg>故事序章
      </RouterLink>
      <RouterLink to="/works" class="sidebar-link" active-class="active"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><rect x="4.2" y="6" width="3.4" height="12" rx="0.7" /><rect x="10.3" y="3.6" width="3.4" height="14.4" rx="0.7" /><rect x="16.4" y="7.2" width="3.4" height="10.8" rx="0.7" /><path d="M3 20.4h18" /></svg>故事书架</RouterLink>
      <RouterLink to="/time" class="sidebar-link" active-class="active"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><path d="M7 3h10M7 21h10" /><path d="M8 3v3.6c0 2.4 1.5 3.4 4 4.9-2.5 1.5-4 2.5-4 4.9V21M16 3v3.6c0 2.4-1.5 3.4-4 4.9 2.5 1.5 4 2.5 4 4.9V21" /></svg>相遇时光</RouterLink>
      <p class="sidebar-label sidebar-label-spaced">分析</p>
      <RouterLink to="/dashboard" class="sidebar-link" active-class="active"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><path d="M4 20V4M4 20h16" /><rect x="8" y="11.5" width="3" height="8.5" rx="0.6" /><rect x="13.5" y="6.5" width="3" height="13.5" rx="0.6" /><rect x="18.6" y="9" width="2.6" height="11" rx="0.6" /></svg>时光账簿</RouterLink>
    </nav>
    <div class="sidebar-bottom">
      <RouterLink to="/settings" class="sidebar-link" active-class="active"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><circle cx="8" cy="15" r="3.4" /><path d="M10.6 12.4 20 3M14.6 8.4l3 3M11.4 5.4l2 2" /></svg>档案设置</RouterLink>
      <button class="sidebar-link theme-toggle-link" @click="toggleTheme" title="切换主题">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><path d="M4 20 15 9" /><path d="M15 9l-2.6-2.6" /><path d="M11 5l1.8-1.8 1.5 1.5" /><path d="M15.5 2.5l1 1" /><path d="M18.5 5.5l1 1" /><path d="M5.5 18.5l1 1" /></svg>切换主题
      </button>
      <div v-if="showTools" class="sidebar-settings"><small>数据保存在本机</small><button class="secondary-button"
          :disabled="busy" @click="quitApp">离开档案馆</button><small v-if="message">{{ message }}</small></div>
      <small class="sidebar-version">WatchTime Desktop · v0.1</small>
    </div>
  </aside>
</template>

<style scoped>
/* ── Custom Title Bar ── */
.title-bar {
  display: flex;
  align-items: center;
  justify-content: space-between;
  height: 32px;
  padding: 0 4px;
  margin: -16px -16px 4px -16px;
  user-select: none;
  flex-shrink: 0;
}

.title-bar-spacer {
  flex: 1;
}

.title-bar-controls {
  display: flex;
  gap: 2px;
}

.title-btn {
  display: flex;
  align-items: center;
  justify-content: center;
  width: 32px;
  height: 28px;
  border: none;
  background: transparent;
  color: var(--text-secondary);
  font-size: 12px;
  cursor: pointer;
  border-radius: 6px;
  transition: all 0.15s ease;
}

.title-btn:hover {
  background: var(--border-light);
  color: var(--text);
}

.title-btn-close:hover {
  background: #f15764;
  color: #fff;
}

.desktop-sidebar {
  position: relative;
  background: var(--sidebar-bg);
  box-shadow: 8px 0 20px rgba(0, 0, 0, .06);
}

.desktop-sidebar::after {
  content: '';
  position: absolute;
  top: 0;
  right: 0;
  width: 1px;
  height: 100%;
  background: linear-gradient(180deg, transparent 5%, var(--theme-accent) 35%, var(--theme-accent) 65%, transparent 95%);
  opacity: .18;
  filter: blur(.2px);
  pointer-events: none;
}

.sidebar-brand {
  display: flex;
  align-items: center;
  gap: 16px;
  padding: 22px 18px;
}

.brand-seal {
  width: 46px;
  height: 46px;
  display: grid;
  place-items: center;
  color: #f6e7c1;
  background: linear-gradient(135deg, #4b3025, #241612);
  border: 1px solid rgba(224, 189, 114, .6);
  border-radius: 50%;
  box-shadow: 0 3px 10px rgba(0, 0, 0, .3), inset 0 0 12px rgba(224, 189, 114, .15);
}

.brand-text strong {
  display: block;
  color: #fff1ce;
  font-family: Georgia, "Times New Roman", serif;
  font-size: 22px;
  letter-spacing: .05em;
}

.brand-text small {
  display: block;
  margin-top: 4px;
  color: #b99b6b;
  font-size: 12px;
  letter-spacing: .15em;
}

.theme-toggle-link {
  background: transparent;
  border: 0;
  text-align: left;
  cursor: pointer;
}
</style>
