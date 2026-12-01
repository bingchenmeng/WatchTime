<script setup>
defineProps({ variant: { type: String, default: 'primary' }, type: { type: String, default: 'button' } })
</script>
<template><button :type="type" class="theme-button" :class="`theme-button-${variant}`"><slot /></button></template>
