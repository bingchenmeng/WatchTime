import { createApp } from 'vue'
import App from './App.vue'
import './style.css'
import './theme/hogwarts.css'
import './theme/celadon.css'
import './theme/maid-whale.css'
import router from './router'
import { initTheme } from './theme/theme-manager'

// In production GitHub Pages, route API calls to VITE_API_BASE_URL.
const apiBase = (import.meta.env.VITE_API_BASE_URL || '').replace(/\/$/, '')
if (apiBase) {
  const nativeFetch = window.fetch.bind(window)
  window.fetch = (input, init) => {
    if (typeof input === 'string' && input.startsWith('/api/')) input = `${apiBase}${input}`
    return nativeFetch(input, init)
  }
}

initTheme()
createApp(App).use(router).mount('#app')
