<script setup>
import { inject, computed } from 'vue'
import { getTheme } from '../../theme/theme-manager'

const { currentThemeId } = inject('themeToggle')

const theme = computed(() => getTheme(currentThemeId.value))

// 稳定随机函数：同一个 seed 每次结果一样
function seededRandom(seed) {
  const x = Math.sin(seed) * 10000
  return x - Math.floor(x)
}

// 根据主题生成粒子
const particles = computed(() => {
  const count = theme.value.atmosphere?.particleCount || 0

  return Array.from({ length: count }, (_, i) => ({
    id: i,

    // 随机位置
    x: seededRandom(i * 17 + 13) * 100,
    y: seededRandom(i * 31 + 27) * 100,

    // 随机大小 1~3px
    size: 1 + seededRandom(i * 43) * 2,

    // 随机透明度
    opacity: 0.2 + seededRandom(i * 59) * 0.4
  }))
})
</script>

<template>
  <div class="theme-background" aria-hidden="true">

    <div class="theme-background-texture"></div>

    <div class="theme-background-ambient"></div>

    <span v-for="p in particles" :key="p.id" class="theme-particle" :style="{
      '--particle-index': p.id,
      '--particle-x': `${p.x}%`,
      '--particle-y': `${p.y}%`,
      '--particle-size': `${p.size}px`,
      '--particle-opacity': p.opacity
    }"></span>

  </div>
</template>