<script setup>
import { onMounted } from 'vue'
defineProps({ variant: { type: String, default: 'default' } })
onMounted(() => console.log('ThemeCard mounted'))
</script>
<template><article class="theme-card" :class="`theme-card-${variant}`"><slot /></article></template>
