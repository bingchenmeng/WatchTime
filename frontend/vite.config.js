import { defineConfig } from 'vite'
import vue from '@vitejs/plugin-vue'

// 开发环境把 /api 请求代理给 Drogon，避免浏览器跨域。
export default defineConfig({
    base: process.env.VITE_BASE_PATH || '/',
    plugins: [vue()],
    server: {
        host: '127.0.0.1',
        port: 5173,
        proxy: {
            '/api': 'http://localhost:5555',
        },
    },
})