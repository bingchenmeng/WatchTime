<script setup>
defineProps({ variant: { type: String, default: 'default' }, open: Boolean })
</script>
<template><div v-if="open" class="theme-modal-backdrop"><section class="theme-modal" :class="`theme-modal-${variant}`"><slot /></section></div></template>
