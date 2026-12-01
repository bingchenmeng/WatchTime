<script setup>
import { apiFetch } from "./api"
import { computed, onMounted, ref } from 'vue'
const worksCopies=['这里收藏着你曾认真看过的每一个故事。','每一部作品，都是一段被你见证过的时光。','故事会结束，但它在你生活里留下的痕迹不会。']
const worksCopy=computed(()=>worksCopies[Math.floor(Date.now()/86400000)%worksCopies.length])
import MediaLibrary from './components/MediaLibrary.vue'
const items=ref([]),loading=ref(false),saving=ref(false),editingId=ref(null),editMedia=ref({}),message=ref('')
async function load(){loading.value=true;try{const r=await apiFetch('/api/media');const b=await r.json();if(r.ok)items.value=Array.isArray(b)?b:[]}finally{loading.value=false}}
function edit(item){editingId.value=item.id;editMedia.value={...item,totalEpisodes:item.totalEpisodes||'',episodeDuration:item.episodeDuration||'',description:item.description||'',notes:item.notes||''}}
function cancel(){editingId.value=null}
async function save(){saving.value=true;try{const r=await apiFetch(`/api/media/${editingId.value}`,{method:'PUT',headers:{'Content-Type':'application/json'},body:JSON.stringify({...editMedia.value,notes:editMedia.value.description||'',totalEpisodes:Number(editMedia.value.totalEpisodes)||0,episodeDuration:Number(editMedia.value.episodeDuration)||0})});if(!r.ok)throw Error('保存失败');editingId.value=null;await load()}catch(e){message.value=e.message}finally{saving.value=false}}
async function add(item){saving.value=true;try{const r=await apiFetch('/api/media', {method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({title:item.title,type:item.type,cover:item.cover||'',totalEpisodes:Number(item.totalEpisodes)||0,episodeDuration:Number(item.episodeDuration)||0,description:item.description||''})});if(!r.ok)throw Error((await r.json()).message||'添加失败');await load()}catch(e){message.value=e.message}finally{saving.value=false}}
onMounted(load)
</script>
<template><main class="works-page"><header class="works-header"><p class="eyebrow">WORKS</p><h1>作品</h1><p>{{ worksCopy }}</p></header><p v-if="message" class="message error">{{message}}</p><MediaLibrary :media-items="items" :loading="loading" :editing-media-id="editingId" :edit-media="editMedia" :saving="saving" @refresh="load" @edit="edit" @cancel-edit="cancel" @save="save" @add-new="add"/></main></template>
<style scoped>.works-page{width:100%;color:var(--text)}.works-header{margin-bottom:28px}.works-header h1{margin:8px 0}.works-header p:last-child{margin:0;color:var(--text-secondary);font-size:15px}</style>
