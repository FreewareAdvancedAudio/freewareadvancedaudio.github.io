<script setup lang="ts">
import { computed } from 'vue'
const props = defineProps<{ view: 'home' | 'build' }>()

const metrics = [
  {
    icon: 'bolt',
    title: 'Speed on ESP32-S3',
    value: '3–12×',
    unit: 'faster than real time',
    summary: 'Every AAC profile, encoding and decoding.',
    rows: [] as { name: string; value: number; label: string; tone: string }[],
    note: '48 kHz stereo music · higher is better'
  },
  {
    icon: 'sliders',
    title: 'Flash per build, ESP32-S3',
    value: 'From 30 KB',
    unit: 'of flash',
    summary: 'For an AAC-LC decoder. Each profile you add costs flash.',
    rows: [
      ['FAAD AAC-LC only', 30.3, 'decode'],
      ['FAAD + HE-AAC v1', 59.9, 'decode'],
      ['FAAD + HE-AAC v2', 71.5, 'decode'],
      ['FAAD defaults (+ xHE-AAC, DAB, DRC)', 172.1, 'decode'],
      ['FAAC AAC-LC only', 37.0, 'encode'],
      ['FAAC + HE-AAC v1 (default)', 46.5, 'encode'],
      ['FAAC + xHE-AAC', 117.2, 'encode']
    ].map(([name, kb, tone]) => ({ name: name as string, value: (kb as number) / 172.1 * 100, label: `${(kb as number).toFixed(1)} KB`, tone: tone as string })),
    note: 'Code + constants + initialized data, two channels · lower is better'
  }
]

const s3Rows = computed(() => speeds.flatMap(({ profile, decode, encode }) => [
  { name: `${profile} decode`, value: decode / speedMax * 100, label: `${decode.toFixed(1)}×`, tone: 'decode' },
  { name: `${profile} encode`, value: encode / speedMax * 100, label: `${encode.toFixed(1)}×`, tone: 'encode' }
]))
const shownMetrics = computed(() => metrics
  .filter(m => (props.view === 'build') === (m.icon === 'sliders'))
  .map(m => m.icon === 'bolt' ? { ...m, rows: s3Rows.value } : m))

// Times real time on an ESP32-S3, 48 kHz stereo music, FAAC 3.2 pre-release. Same runs as Esp32Budget.vue.
const speeds = [
  { profile: 'AAC-LC', decode: 12.2, encode: 5.0 },
  { profile: 'HE-AAC v1', decode: 5.1, encode: 5.2 },
  { profile: 'HE-AAC v2', decode: 5.3, encode: 3.4 },
  { profile: 'xHE-AAC', decode: 4.6, encode: 4.0 }
]

const speedMax = 13
</script>

<template>
  <div class="esp32-showcase">
    <div class="esp32-metric-grid esp32-metric-grid--single">
      <article v-for="metric in shownMetrics" :key="metric.title" class="esp32-card">
        <div class="esp32-card-heading">
          <i :class="`fa-solid fa-${metric.icon}`" aria-hidden="true"></i>
          <h3>{{ metric.title }}</h3>
        </div>
        <div class="esp32-card-value">{{ metric.value }} <span>{{ metric.unit }}</span></div>
        <p class="esp32-card-summary">{{ metric.summary }}</p>
        <div class="esp32-resource-rows">
          <div v-for="row in metric.rows" :key="row.name" class="esp32-resource-row">
            <div class="esp32-resource-label"><span>{{ row.name }}</span><strong>{{ row.label }}</strong></div>
            <div class="esp32-track" aria-hidden="true">
              <div class="esp32-fill" :class="`esp32-fill--${row.tone}`" :style="{ width: `${row.value}%` }"></div>
            </div>
          </div>
        </div>
        <p class="esp32-card-note">{{ metric.note }}</p>
      </article>
    </div>
  </div>
</template>
