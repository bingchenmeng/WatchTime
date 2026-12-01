<script setup>
defineProps({ type: { type: String, default: 'surface' } })
</script>
<template><div class="theme-material" :class="`material-${type}`"><slot /></div></template>
