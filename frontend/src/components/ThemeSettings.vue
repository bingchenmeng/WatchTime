<script setup>
import { computed } from 'vue'
import { themes } from '../theme/theme-config'
const props = defineProps({ currentThemeId: { type: String, required: true } })
const emit = defineEmits(['select'])
const current = computed(() => themes.find(theme => theme.id === props.currentThemeId) || themes[0])
</script>
<template>
  <section class="theme-settings">
    <div class="theme-current-preview"><div class="preview-swatch" :style="{ background: current.colors.primary }"></div><div class="preview-copy"><strong>{{ current.icon }} {{ current.name }}</strong><small>{{ current.description }}</small></div><span class="theme-current-badge">使用中</span></div>
    <div class="theme-grid">
      <button v-for="theme in themes" :key="theme.id" class="theme-option" :class="{ selected: theme.id === currentThemeId }" @click="emit('select', theme.id)">
        <div class="theme-preview" :style="{ background: theme.colors.background, borderColor: theme.colors.border }"><span class="preview-dot" :style="{ background: theme.colors.primary }"></span><span class="preview-dot" :style="{ background: theme.colors.secondary }"></span><span class="preview-dot" :style="{ background: theme.colors.accent }"></span><i :style="{ background: theme.colors.surface, borderColor: theme.colors.border }"></i><i :style="{ background: theme.colors.primary }"></i></div>
        <span class="theme-option-title">{{ theme.icon }} {{ theme.name }}</span><small>{{ theme.description }}</small><span v-if="theme.id === currentThemeId" class="theme-check">✓</span>
      </button>
    </div>
  </section>
</template>
<style scoped>
.theme-settings{display:grid;gap:10px}.theme-current-preview{display:flex;align-items:center;gap:10px;padding:10px;border:1px solid var(--border);border-radius:var(--radius);background:var(--card)}.preview-swatch{width:30px;height:30px;border-radius:9px;flex:0 0 auto}.preview-copy{min-width:0;display:grid;gap:3px}.preview-copy strong{color:var(--text);font-size:12px}.preview-copy small{overflow:hidden;color:var(--text-tertiary);text-overflow:ellipsis;white-space:nowrap}.theme-current-badge{margin-left:auto;padding:3px 7px;border-radius:999px;color:var(--primary);background:var(--primary-light);font-size:10px;white-space:nowrap}.theme-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px;max-height:420px;overflow:auto;padding:2px}.theme-option{position:relative;display:grid;gap:5px;padding:8px;border:1px solid var(--border);border-radius:var(--radius);background:var(--card);color:var(--text);text-align:left}.theme-option:hover,.theme-option.selected{border-color:var(--primary);background:var(--primary-light);transform:none}.theme-option small{color:var(--text-tertiary);font-size:10px;line-height:1.35}.theme-option-title{overflow:hidden;font-size:11px;font-weight:600;text-overflow:ellipsis;white-space:nowrap}.theme-preview{position:relative;display:flex;align-items:center;gap:4px;height:38px;padding:6px;overflow:hidden;border:1px solid;border-radius:7px}.preview-dot{width:8px;height:8px;border-radius:50%}.theme-preview i{position:absolute;right:6px;bottom:6px;width:32px;height:17px;border:1px solid;border-radius:3px}.theme-preview i:last-child{right:10px;bottom:10px;width:18px;height:3px;border:0}.theme-check{position:absolute;top:6px;right:7px;display:grid;width:16px;height:16px;place-items:center;border-radius:50%;color:var(--on-primary);background:var(--primary);font-size:10px}
</style>
