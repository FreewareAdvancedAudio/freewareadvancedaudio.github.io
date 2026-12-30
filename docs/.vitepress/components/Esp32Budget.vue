<script setup lang="ts">
import { computed, ref } from 'vue'

// Measured on the boards with FAAC 3.2 pre-releases, f58a8c8b and, for encoding xHE-AAC speech, e2c0e82f; see "Benchmark notes" on the ESP32 page.
// cpu: percent of one 240 MHz core. heap: peak KB. Pairs are [ESP32-S3, classic ESP32].
// cpuFlash is the classic ESP32 with tables in flash; the S3 does not slow down.
// stack: KB to give the task, above the measured use. build: the smallest one that has the profile.
type Job = { label: string; cpu: number[]; heap: number[]; cpuFlash: number; stack: number; build: string }
const jobs: Record<'decode' | 'encode', Record<string, Job>> = {
  decode: {
    lc: { label: 'AAC-LC, 128 kbps stereo', cpu: [8.2, 9.3], heap: [41, 41], cpuFlash: 11.4, stack: 4, build: 'dLc' },
    he1: { label: 'HE-AAC v1, 48 kbps stereo', cpu: [19.7, 21.3], heap: [90, 90], cpuFlash: 23.9, stack: 12, build: 'dHe1' },
    he2: { label: 'HE-AAC v2, 32 kbps stereo', cpu: [19.0, 20.7], heap: [111, 112], cpuFlash: 28.7, stack: 12, build: 'dHe2' },
    xhe: { label: 'xHE-AAC, 48 kbps stereo', cpu: [21.7, 24.4], heap: [98, 109], cpuFlash: 26.7, stack: 12, build: 'dXhe' },
    voice: { label: 'Voice: AAC-LC, 24 kHz mono', cpu: [1.8, 2.1], heap: [41, 41], cpuFlash: 2.5, stack: 4, build: 'dLc' },
    speech: { label: 'Voice: xHE-AAC, 16 kHz mono', cpu: [4.3, 4.9], heap: [52, 57], cpuFlash: 5.3, stack: 12, build: 'dXhe' }
  },
  encode: {
    lc: { label: 'AAC-LC, 128 kbps stereo', cpu: [20.0, 25.2], heap: [66, 66], cpuFlash: 30.7, stack: 4, build: 'eLc' },
    he1: { label: 'HE-AAC v1, 48 kbps stereo', cpu: [19.3, 25.6], heap: [81, 82], cpuFlash: 27.8, stack: 4, build: 'eHe1' },
    he2: { label: 'HE-AAC v2, 32 kbps stereo', cpu: [29.0, 39.4], heap: [84, 85], cpuFlash: 41.3, stack: 4, build: 'eHe2' },
    xhe: { label: 'xHE-AAC, 48 kbps stereo', cpu: [24.7, 31.7], heap: [84, 84], cpuFlash: 34.3, stack: 4, build: 'eXhe' },
    voice: { label: 'Voice: AAC-LC, 24 kHz mono', cpu: [4.4, 6.7], heap: [38, 39], cpuFlash: 7.5, stack: 4, build: 'eLc' },
    speech: { label: 'Voice: xHE-AAC, 16 kHz mono', cpu: [31.7, 34.5], heap: [58, 60], cpuFlash: 35.7, stack: 4, build: 'eXhe' }
  }
}
// Flash and static RAM in KB on an ESP32-S3: [tables in RAM, tables in flash].
const builds: Record<string, { flash: number[]; ram: number[] }> = {
  dLc: { flash: [30, 57], ram: [32, 1] },
  dHe1: { flash: [60, 88], ram: [36, 1] },
  dHe2: { flash: [72, 107], ram: [46, 1] },
  dXhe: { flash: [172, 235], ram: [58, 1] },
  eLc: { flash: [37, 55], ram: [20, 1] },
  eHe1: { flash: [47, 64], ram: [20, 1] },
  eHe2: { flash: [57, 75], ram: [20, 1] },
  eXhe: { flash: [117, 140], ram: [23, 5] }
}

const board = ref(0)
const task = ref<'decode' | 'encode'>('decode')
const profile = ref('he1')
const flashTables = ref(false)
const free = ref(160)
const scale = 300

const job = computed(() => jobs[task.value][profile.value])
const table = computed(() => flashTables.value ? 1 : 0)
const cpu = computed(() => board.value === 1 && flashTables.value ? job.value.cpuFlash : job.value.cpu[board.value])
const parts = computed(() => [
  { key: 'heap', label: 'Heap', kb: job.value.heap[board.value] },
  { key: 'stack', label: 'Task stack', kb: job.value.stack },
  { key: 'tables', label: 'Lookup tables', kb: builds[job.value.build].ram[table.value] }
])
const total = computed(() => parts.value.reduce((sum, part) => sum + part.kb, 0))
const left = computed(() => free.value - total.value)
const verdict = computed(() => {
  if (left.value >= 20) return { ok: true, text: `Fits, with ${left.value} KB to spare.` }
  if (left.value >= 0) return { ok: true, text: `Just fits, with ${left.value} KB to spare. Free RAM is split into regions, so test it.` }
  const saved = flashTables.value ? 0 : builds[job.value.build].ram[0] - builds[job.value.build].ram[1]
  return { ok: false, text: `Short by ${-left.value} KB. ${saved >= -left.value ? 'Tables in flash would make it fit.' : 'Use PSRAM, or a lighter profile.'}` }
})
</script>

<template>
  <figure class="esp32-chart-card budget" aria-labelledby="budget-caption">
    <figcaption id="budget-caption">Will it fit next to your app?</figcaption>
    <div class="budget-controls">
      <label>Board
        <select v-model.number="board"><option :value="0">ESP32-S3</option><option :value="1">Classic ESP32</option></select>
      </label>
      <label>Job
        <select v-model="task"><option value="decode">Play (decode)</option><option value="encode">Record (encode)</option></select>
      </label>
      <label>Audio
        <select v-model="profile"><option v-for="(item, key) in jobs[task]" :key="key" :value="key">{{ item.label }}</option></select>
      </label>
      <label class="budget-check"><input v-model="flashTables" type="checkbox"> Tables in flash</label>
    </div>
    <label class="budget-free">Internal RAM free in your app: <strong>{{ free }} KB</strong>
      <input v-model.number="free" type="range" min="40" :max="scale" step="10">
    </label>

    <div class="budget-bar" role="img" :aria-label="`Needs ${total} KB of ${free} KB free: ${parts.map(p => `${p.label} ${p.kb} KB`).join(', ')}`">
      <div v-for="part in parts" :key="part.key" :class="`budget-part budget-part--${part.key}`" :style="{ width: `${part.kb / scale * 100}%` }"></div>
      <div class="budget-limit" :style="{ left: `${free / scale * 100}%` }"></div>
    </div>
    <ul class="budget-legend">
      <li v-for="part in parts" :key="part.key"><span :class="`budget-swatch budget-part--${part.key}`"></span>{{ part.label }} {{ part.kb }} KB</li>
      <li><span class="budget-swatch budget-swatch--limit"></span>Your free RAM</li>
    </ul>

    <p class="budget-verdict" aria-live="polite"><i :class="`fa-solid ${verdict.ok ? 'fa-circle-check' : 'fa-triangle-exclamation'}`" aria-hidden="true"></i> {{ verdict.text }}</p>
    <dl class="budget-facts">
      <div><dt>Internal RAM</dt><dd>{{ total }} KB</dd></div>
      <div><dt>CPU, one core</dt><dd>{{ Math.round(cpu) }}%</dd></div>
      <div><dt>Speed</dt><dd>{{ (100 / cpu).toFixed(1) }}×</dd></div>
      <div><dt>Flash</dt><dd>{{ builds[job.build].flash[table] }} KB</dd></div>
    </dl>
    <p class="esp32-chart-note">Smallest build with that profile, for two channels. Your PCM and network buffers come on top.</p>
  </figure>
</template>

<style scoped>
.budget-controls { display: flex; flex-wrap: wrap; gap: 14px; align-items: end; margin: 20px 0; }
.budget-controls label { display: grid; gap: 4px; font-size: 13px; color: var(--vp-c-text-2); }
.budget-controls select { padding: 7px 10px; border: 1px solid var(--vp-c-divider); border-radius: 8px; background: var(--vp-c-bg); color: var(--vp-c-text-1); font-size: 14px; }
.budget-controls .budget-check { display: flex; gap: 8px; align-items: center; padding: 8px 0; font-size: 14px; color: var(--vp-c-text-1); }
.budget-free { display: block; font-size: 14px; }
.budget-free input { display: block; width: 100%; margin: 6px 0 0; accent-color: #06a9c9; }
.budget-bar { position: relative; display: flex; gap: 2px; height: 26px; margin: 14px 0 12px; border-radius: 4px; background: var(--vp-c-bg); }
.budget-part { height: 100%; }
.budget-part--heap { background: #06a9c9; }
.budget-part--stack { background: #8b6cf0; }
.budget-part--tables { background: #e76624; }
.budget-limit { position: absolute; top: -6px; bottom: -6px; width: 2px; background: var(--vp-c-text-1); }
.budget-legend { display: flex; flex-wrap: wrap; gap: 6px 18px; margin: 0; padding: 0; list-style: none; font-size: 13px; color: var(--vp-c-text-2); }
.budget-legend li { display: flex; gap: 7px; align-items: center; margin: 0; }
.budget-swatch { width: 12px; height: 12px; border-radius: 3px; }
.budget-swatch--limit { width: 2px; background: var(--vp-c-text-1); }
.budget-verdict { margin: 18px 0; font-size: 16px; font-weight: 600; }
.budget-facts { display: grid; grid-template-columns: repeat(auto-fit, minmax(110px, 1fr)); gap: 12px; margin: 0; }
.budget-facts dt { font-size: 12px; font-weight: 400; color: var(--vp-c-text-2); }
.budget-facts dd { margin: 0; font-size: 20px; font-weight: 600; }
</style>
