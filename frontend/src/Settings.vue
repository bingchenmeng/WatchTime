<script setup>
import { inject } from 'vue'
import ThemeSettings from './components/ThemeSettings.vue'

const { currentThemeId, selectTheme } = inject('themeToggle')
</script>

<template>
  <main class="settings-page page-shell">
    <header class="settings-header">
      <p class="eyebrow">PREFERENCES</p>
      <h1>设置</h1>
      <p>管理 WatchTime 的外观、数据和使用偏好。</p>
    </header>

    <section class="settings-section">
      <div class="settings-section-heading">
        <div><p class="section-number">01 / APPEARANCE</p><h2>外观与主题</h2><p>选择一个完整的视觉空间，让你的观影档案拥有自己的气质。</p></div>
      </div>
      <div class="settings-card"><ThemeSettings :current-theme-id="currentThemeId" @select="selectTheme" /></div>
    </section>

    <section class="settings-section settings-placeholder-section">
      <div class="settings-section-heading"><div><p class="section-number">02 / DATA</p><h2>数据管理</h2><p>这里将集中管理备份、恢复、导入和导出功能。</p></div><span class="coming-soon">即将加入</span></div>
      <div class="settings-card settings-placeholder"><span class="placeholder-icon">◇</span><div><strong>你的数据属于你</strong><p>未来可以在这里备份数据库、导出观看记录，或从其他设备恢复档案。</p></div></div>
    </section>

    <section class="settings-section settings-placeholder-section">
      <div class="settings-section-heading"><div><p class="section-number">03 / APPLICATION</p><h2>应用设置</h2><p>更多应用行为和快捷操作设置将放在这里。</p></div><span class="coming-soon">即将加入</span></div>
      <div class="settings-card settings-placeholder"><span class="placeholder-icon">⚙</span><div><strong>让 WatchTime 更适合你</strong><p>未来可配置启动行为、记录偏好和通知方式。</p></div></div>
    </section>
  </main>
</template>

<style scoped>
.settings-page{max-width:1080px}.settings-header{margin-bottom:36px}.settings-header h1{margin:8px 0}.settings-header>p:last-child{margin:0;color:var(--text-secondary);font-size:15px}.settings-section{margin-bottom:32px}.settings-section-heading{display:flex;align-items:flex-start;justify-content:space-between;gap:20px;margin-bottom:14px}.settings-section-heading h2{margin:5px 0 7px;font-size:20px}.settings-section-heading p:last-child{margin:0;color:var(--text-secondary);font-size:14px}.settings-card{padding:24px;border:1px solid var(--border);border-radius:var(--radius-lg);background:var(--card);box-shadow:var(--shadow)}.settings-placeholder{display:flex;align-items:center;gap:16px;color:var(--text-secondary)}.settings-placeholder p{margin:6px 0 0;color:var(--text-tertiary);font-size:13px;line-height:1.6}.placeholder-icon{display:grid;width:42px;height:42px;place-items:center;border-radius:var(--radius);color:var(--primary);background:var(--primary-light);font-size:22px}.coming-soon{padding:5px 9px;border:1px solid var(--border);border-radius:999px;color:var(--text-tertiary);font-size:11px;white-space:nowrap}@media(max-width:600px){.settings-page{padding:20px 16px 48px}.settings-card{padding:16px}.settings-section-heading{display:block}.coming-soon{display:inline-block;margin-top:12px}}
</style>
