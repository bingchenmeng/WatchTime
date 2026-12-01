import { createRouter, createWebHashHistory } from 'vue-router'
import Home from './components/Home.vue'
import MediaTime from './MediaTime.vue'
import Dashboard from './Dashboard.vue'
import MediaDetail from './MediaDetail.vue'
import MediaEdit from './MediaEdit.vue'
import Works from './Works.vue'
import Settings from './Settings.vue'

const router = createRouter({
    history: createWebHashHistory(),
    routes: [
        { path: '/', component: Home },
        { path: '/works', component: Works },
        { path: '/time', component: MediaTime },
        { path: '/dashboard', component: Dashboard },
        { path: '/settings', component: Settings },
        { path: '/media/:id', component: MediaDetail },
        { path: '/media/:id/edit', component: MediaEdit },
    ],
})

export default router
