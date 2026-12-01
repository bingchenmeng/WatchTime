<script setup>
import { onMounted } from 'vue'
defineProps({ open: Boolean })
onMounted(() => console.log('ScrollModal mounted'))
defineEmits(['close'])
</script>
<template><div v-if="open" class="scroll-modal-backdrop"><section class="scroll-modal"><header class="scroll-modal-top"><span class="scroll-modal-knob"></span><span class="scroll-modal-shaft"></span><span class="scroll-modal-knob"></span></header><div class="scroll-modal-content"><slot /></div><footer class="scroll-modal-bottom"><span class="scroll-modal-knob"></span><span class="scroll-modal-shaft"></span><span class="scroll-modal-knob"></span></footer></section></div></template>
