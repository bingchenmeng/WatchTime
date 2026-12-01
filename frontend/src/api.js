// Tauri desktop uses the local C++ sidecar; Vite dev keeps using its proxy.
export const API_BASE_URL = (import.meta.env.VITE_API_BASE_URL || (import.meta.env.DEV ? '' : 'http://127.0.0.1:5555')).replace(/\/$/, '')
export function apiUrl(path) { return `${API_BASE_URL}${path}` }

// The bundled backend starts alongside the Tauri window. Retry short-lived
// connection failures so the first dashboard load does not report a false
// "history failed" error while Drogon is still starting.
export async function apiFetch(path, options = {}) {
  const attempts = options.retryAttempts ?? 15
  const delayMs = options.retryDelayMs ?? 250
  const requestOptions = { ...options }
  delete requestOptions.retryAttempts
  delete requestOptions.retryDelayMs
  let lastError
  for (let attempt = 0; attempt < attempts; attempt++) {
    try {
      const response = await fetch(apiUrl(path), requestOptions)
      return response
    } catch (error) {
      lastError = error
      if (attempt + 1 < attempts) await new Promise(resolve => setTimeout(resolve, delayMs))
    }
  }
  throw lastError
}
