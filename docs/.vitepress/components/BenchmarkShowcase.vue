<script setup lang="ts">
import { computed, onBeforeUnmount, onMounted, ref } from 'vue'

const props = defineProps<{ view: 'resources' | 'decoder' | 'speed' | 'quality' | 'profiles' }>()

// Published snapshot: leaderboard gist of a FAAC 3.2 pre-release build, 2026-12-30. Do not mix with local runs.
// Speeds are per profile, on the clips every library with the profile handles. The cards show AAC-LC,
// the one profile all of them share.
const encoders = [
  { name: 'FAAC', speed: 764 },
  { name: 'FDK-AAC', speed: 322 },
  { name: 'Apple AAC', speed: 188 },
  { name: 'Ittiam AAC', speed: 154 },
  { name: 'FFmpeg AAC', speed: 93 }
]
const encoderMetrics = [
  { key: 'speed' as const, title: 'Encoding speed, AAC-LC', icon: 'gauge-high', value: '764×', unit: 'real time', summary: '2.4× as fast as FDK-AAC, the next fastest', max: 764, format: (n: number) => `${Math.round(n).toLocaleString('en-US')}×`, note: 'Times real time on an M1 Pro · higher is better' }
]
const decoders = [
  { name: 'FAAD3', speed: 2675 },
  { name: 'Apple AAC', speed: 1329 },
  { name: 'FDK-AAC', speed: 1190 },
  { name: 'Helix AAC', speed: 1117 },
  { name: 'FFmpeg AAC', speed: 646 },
  { name: 'Ittiam AAC', speed: 206 }
]
const decoderMetrics = [
  { key: 'speed' as const, title: 'Decoding speed, AAC-LC', icon: 'gauge-high', value: '2,675×', unit: 'real time', summary: '2.0× as fast as Apple AAC, the next fastest', max: 2675, format: (n: number) => `${Math.round(n).toLocaleString('en-US')}×`, note: 'Times real time on an M1 Pro · higher is better' }
]
const metrics = computed(() => props.view === 'decoder' ? decoderMetrics : encoderMetrics)
const implementations = computed(() => props.view === 'decoder' ? decoders : encoders)
const cards = computed(() => props.view === 'speed'
  ? [{ metric: encoderMetrics[0], rows: encoders, label: 'Encoding' }, { metric: decoderMetrics[0], rows: decoders, label: 'Decoding' }]
  : [{ metric: metrics.value[0], rows: implementations.value, label: '' }])

// 48 kHz stereo average MOS, 16–320 kbps. Published snapshot; null means not published.
const rates = [16, 24, 32, 40, 48, 64, 80, 96, 128, 160, 192, 256, 320]
type Series = { name: string; color: string; dash: string; values: (number | null)[] }
// Each encoder at its higher-scoring profile for each bitrate.
const bestOf = (lc: (number | null)[], he: (number | null)[]) => lc.map((value, index) => {
  const both = [value, he[index]].filter((v): v is number => v !== null)
  return both.length ? Math.max(...both) : null
})
// FAAC's own scores by profile, also used in the comparisons below.
const faacProfiles = {
  lc: [1.950, 3.268, 3.753, 3.971, 4.176, 4.470, 4.614, 4.741, 4.868, 4.926, 4.955, 4.982, 4.991],
  he1: [2.914, 3.475, 3.846, 4.168, 4.351, 4.574, 4.696, 4.760, 4.814, 4.832, 4.836, 4.837, null],
  he2: [3.067, 3.303, 3.491, 3.689, 3.750, 3.805, 3.824, 3.829, 3.830, null, null, null, null],
  xhe: [3.321, 3.821, 4.163, 4.343, 4.479, 4.647, 4.735, 4.781, 4.884, 4.933, 4.959, 4.983, 4.991]
}
// Colors pass a separation check against the #0f172a background, for normal and color-blind vision.
// One pair is close for color-blind readers, so the dashes are needed too.
// The two groups answer different questions: what a default FAAC build gives any AAC player, and what xHE-AAC adds.
const groups: Record<'aac' | 'xhe' | 'profiles', Series[]> = {
  profiles: [
    { name: 'AAC-LC', color: '#e76624', dash: '', values: faacProfiles.lc },
    { name: 'HE-AAC v1', color: '#8b6cf0', dash: '8 3 2 3', values: faacProfiles.he1 },
    { name: 'HE-AAC v2', color: '#2f9e44', dash: '6 3', values: faacProfiles.he2 },
    { name: 'xHE-AAC', color: '#06a9c9', dash: '', values: faacProfiles.xhe },
    // libopus 1.5.2, VBR, requested bitrates adjusted so that each average lands on the target. Same 49 clips and scoring
    // as the 3.2 leaderboard but run separately; FAAC rescored in that setup came out 0.005 to 0.035 above these values.
    { name: 'Opus', color: '#64748b', dash: '2 4', values: [3.227, 3.712, 4.012, 4.209, 4.368, 4.607, 4.724, 4.802, 4.900, 4.936, 4.956, 4.977, 4.988] }
  ],
  aac: [
    { name: 'FAAC', color: '#06a9c9', dash: '', values: bestOf(faacProfiles.lc, faacProfiles.he1) },
    { name: 'FDK-AAC', color: '#e76624', dash: '', values: bestOf(
      [1.710, 2.164, 2.567, 2.760, 2.951, 4.221, 4.606, 4.718, 4.826, 4.880, 4.927, 4.953, 4.960],
      [2.157, 3.321, 3.836, 4.134, 4.267, 4.526, 4.666, 4.742, 4.815, 4.844, 4.854, 4.857, null]) },
    { name: 'Apple AAC', color: '#d6409f', dash: '6 3', values: bestOf(
      [1.483, 1.547, 2.514, 2.861, 2.864, 3.950, 4.557, 4.664, 4.847, 4.919, 4.958, 4.980, 4.992],
      [null, 2.582, 3.798, 4.041, 4.215, 4.462, null, null, null, null, null, null, null]) },
    { name: 'FFmpeg AAC', color: '#8b6cf0', dash: '2 4', values: bestOf(
      [2.318, 2.323, 2.347, 2.539, 3.625, 4.307, 4.536, 4.681, 4.801, 4.886, 4.929, 4.935, 4.943],
      [null, null, null, null, null, null, null, null, null, null, null, null, null]) },
    { name: 'Ittiam AAC', color: '#2f9e44', dash: '8 3 2 3', values: bestOf(
      [1.642, 2.022, 2.503, 2.763, 2.964, 4.269, 4.596, 4.709, 4.813, 4.867, 4.941, 4.975, 4.985],
      [2.087, 3.240, 3.796, 4.088, 4.201, 4.498, 4.627, 4.734, 4.841, 4.890, 4.910, 4.914, null]) }
  ],
  xhe: [
    { name: 'FAAC', color: '#06a9c9', dash: '', values: faacProfiles.xhe },
    { name: 'FDK (Android)', color: '#e76624', dash: '', values: [3.162, 3.541, 3.677, 4.169, 4.338, 4.565, 4.658, 4.745, 4.842, 4.911, 4.954, 4.982, 4.993] },
    { name: 'exhale', color: '#8b6cf0', dash: '6 3', values: [null, null, null, 4.239, 4.338, 4.544, 4.660, 4.745, 4.849, 4.919, 4.954, null, null] },
    { name: 'Ittiam', color: '#2f9e44', dash: '8 3 2 3', values: [null, null, null, null, null, 4.405, null, 4.718, null, null, null, null, null] },
    { name: 'FAAC without xHE-AAC', color: '#64748b', dash: '2 4', values: bestOf(faacProfiles.lc, faacProfiles.he1) }
  ]
}
const group = ref<'aac' | 'xhe'>('aac')
const qualitySeries = computed(() => props.view === 'profiles' ? groups.profiles : groups[group.value])
// Draw FAAC last so it sits on top where curves overlap.
const plottedSeries = computed(() => [...qualitySeries.value]
  .filter(series => series.values.some(value => value !== null))
  .sort((a, b) => Number(a.name === 'FAAC') - Number(b.name === 'FAAC')))

// A value without neighbors has no line, so it needs a dot of its own.
const isolated = (values: (number | null)[], index: number) => values[index] !== null && (values[index - 1] ?? null) === null && (values[index + 1] ?? null) === null

const minRate = rates[0]
const maxRate = rates[rates.length - 1]
const chart = { width: 760, height: 320, top: 18, right: 18, bottom: 38, left: 46 }
const plotWidth = chart.width - chart.left - chart.right
const plotHeight = chart.height - chart.top - chart.bottom
const logSpan = Math.log2(maxRate) - Math.log2(minRate)
const xFor = (rate: number) => chart.left + (Math.log2(rate) - Math.log2(minRate)) / logSpan * plotWidth
const yFor = (score: number) => chart.top + (5 - score) / 4 * plotHeight
const xTicks = [16, 32, 64, 128, 320]
const yTicks = [1, 2, 3, 4, 5]
const linePoints = (values: (number | null)[]) => values
  .map((value, index) => value === null ? null : `${xFor(rates[index]).toFixed(1)},${yFor(value).toFixed(1)}`)
  .filter(Boolean)
  .join(' ')

// Selected bitrate: drag the marker (or use arrow keys) to move it; the panels below follow it.
const selectedIndex = ref(rates.indexOf(48))
const selectedRate = computed(() => rates[selectedIndex.value])
const dragging = ref(false)
// Until the reader touches the chart, the marker pulses and sweeps once to show it moves.
const touched = ref(false)
const chartEl = ref<SVGElement | null>(null)
let demoTimer: ReturnType<typeof setInterval> | undefined
let observer: IntersectionObserver | undefined
const stopDemo = () => { touched.value = true; if (demoTimer) clearInterval(demoTimer); observer?.disconnect() }
onMounted(() => {
  if (props.view !== 'quality' || !chartEl.value || typeof IntersectionObserver === 'undefined') return
  if (window.matchMedia?.('(prefers-reduced-motion: reduce)').matches) return
  observer = new IntersectionObserver(entries => {
    if (!entries.some(entry => entry.isIntersecting) || touched.value) return
    observer?.disconnect()
    const start = selectedIndex.value
    const path = [1, 2, 3, 4, 3, 2, 1, 0].map(step => Math.min(rates.length - 1, start + step))
    let i = 0
    demoTimer = setInterval(() => {
      if (touched.value || i >= path.length) { clearInterval(demoTimer); return }
      selectedIndex.value = path[i++]
    }, 260)
  }, { threshold: 0.6 })
  observer.observe(chartEl.value)
})
onBeforeUnmount(() => { if (demoTimer) clearInterval(demoTimer); observer?.disconnect() })
const indexAt = (event: PointerEvent) => {
  const rect = (event.currentTarget as SVGElement).getBoundingClientRect()
  const svgX = (event.clientX - rect.left) / rect.width * chart.width
  const fraction = Math.min(1, Math.max(0, (svgX - chart.left) / plotWidth))
  const target = Math.log2(minRate) + fraction * logSpan
  let best = 0
  rates.forEach((rate, index) => { if (Math.abs(Math.log2(rate) - target) < Math.abs(Math.log2(rates[best]) - target)) best = index })
  return best
}
const onDown = (event: PointerEvent) => {
  stopDemo()
  dragging.value = true
  ;(event.currentTarget as SVGElement).setPointerCapture(event.pointerId)
  selectedIndex.value = indexAt(event)
}
const onMove = (event: PointerEvent) => { if (dragging.value) selectedIndex.value = indexAt(event) }
const onUp = () => { dragging.value = false }
const onKey = (event: KeyboardEvent) => {
  stopDemo()
  const step = event.key === 'ArrowRight' || event.key === 'ArrowUp' ? 1 : event.key === 'ArrowLeft' || event.key === 'ArrowDown' ? -1 : 0
  if (event.key === 'Home') selectedIndex.value = 0
  else if (event.key === 'End') selectedIndex.value = rates.length - 1
  else if (step) selectedIndex.value = Math.min(rates.length - 1, Math.max(0, selectedIndex.value + step))
  else return
  event.preventDefault()
}

// Magnified view: the selected bitrate and its two neighbours either side, y-axis fitted to that window.
const zoom = computed(() => {
  const from = Math.max(0, selectedIndex.value - 2)
  const to = Math.min(rates.length - 1, selectedIndex.value + 2)
  const indices: number[] = []
  for (let i = from; i <= to; i++) indices.push(i)
  const all = plottedSeries.value.flatMap(series => indices.map(i => series.values[i])).filter((v): v is number => v !== null)
  const lo = Math.min(...all)
  const hi = Math.max(...all)
  const pad = Math.max((hi - lo) * 0.12, 0.01)
  const yMin = Math.max(1, lo - pad)
  const yMax = Math.min(5, hi + pad)
  const step = [0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1].find(candidate => (yMax - yMin) / candidate <= 6) ?? 1
  const ticks: number[] = []
  for (let t = Math.ceil(yMin / step) * step; t <= yMax + 1e-9; t += step) ticks.push(Math.round(t * 1000) / 1000)
  const g = { width: 380, height: 250, top: 14, right: 14, bottom: 34, left: 44 }
  const w = g.width - g.left - g.right
  const h = g.height - g.top - g.bottom
  const l0 = Math.log2(rates[from])
  const span = Math.log2(rates[to]) - l0
  return {
    g, indices, ticks, decimals: step < 0.1 ? 2 : 1, yMin, yMax, from: rates[from], to: rates[to],
    x: (rate: number) => g.left + (Math.log2(rate) - l0) / span * w,
    y: (score: number) => g.top + (yMax - score) / (yMax - yMin) * h
  }
})
const zoomPoints = (values: (number | null)[]) => zoom.value.indices
  .filter(i => values[i] !== null)
  .map(i => `${zoom.value.x(rates[i]).toFixed(1)},${zoom.value.y(values[i] as number).toFixed(1)}`)
  .join(' ')

const bars = computed(() => {
  const faac = qualitySeries.value[0].values[selectedIndex.value]
  return qualitySeries.value
    .map(series => ({ name: series.name, color: series.color, value: series.values[selectedIndex.value] }))
    .filter(bar => bar.value !== null)
    // Rank by the real score so the bars always agree with the line chart, even when two scores round to the same 2 decimals.
    .sort((a, b) => (b.value as number) - (a.value as number))
    .map(bar => ({ ...bar, pct: ((bar.value as number) - 1) / 4 * 100, delta: props.view === 'profiles' || bar.name === 'FAAC' || faac === null ? null : (bar.value as number) - faac }))
})
const qualityAria = computed(() => `Line chart of average MOS from ${minRate} to ${maxRate} kbps, log scale, for ${plottedSeries.value.map(series => series.name).join(', ')}. Currently selected: ${selectedRate.value} kbps. Use the arrow keys to change it.`)
const displayScore = (score: number | null) => score === null ? '—' : score.toFixed(3)
</script>

<template>
  <div v-if="view !== 'quality' && view !== 'profiles'" :class="['resource-cards', { 'resource-cards--single': view !== 'speed' }]" :aria-label="view === 'speed' ? 'Measured AAC encoder and decoder throughput' : view === 'decoder' ? 'Measured AAC decoder throughput' : 'Measured AAC encoder throughput'">
    <article v-for="card in cards" :key="card.metric.title" class="metric-card">
      <div class="metric-heading"><i :class="`fa-solid fa-${card.metric.icon}`" aria-hidden="true"></i><h3>{{ card.metric.title }}</h3></div>
      <div class="metric-value">{{ card.metric.value }} <span>{{ card.metric.unit }}</span></div>
      <p class="metric-summary">{{ card.metric.summary }}</p>
      <div class="resource-rows">
        <div v-for="encoder in card.rows" :key="encoder.name" class="resource-row" :class="{ 'is-faac': encoder.name === 'FAAC' || encoder.name === 'FAAD3' }">
          <div class="resource-label"><span>{{ encoder.name }}</span><strong>{{ card.metric.format(encoder[card.metric.key]) }}</strong></div>
          <div class="resource-track" aria-hidden="true"><div :style="{ width: `${encoder[card.metric.key] / card.metric.max * 100}%` }"></div></div>
        </div>
      </div>
      <p class="metric-note">{{ card.metric.note }}</p>
    </article>
  </div>

  <figure v-else class="quality-chart" aria-labelledby="quality-chart-caption">
    <figcaption id="quality-chart-caption">{{ view === 'profiles' ? 'FAAC by AAC profile, and Opus · ' : '' }}48 kHz stereo · average objective MOS across 16–320 kbps · higher is better</figcaption>

    <div v-if="view === 'quality'" class="group-toggle" role="group" aria-label="AAC formats to compare">
      <button type="button" :aria-pressed="group === 'aac'" @click="group = 'aac'">AAC-LC and HE-AAC v1</button>
      <button type="button" :aria-pressed="group === 'xhe'" @click="group = 'xhe'">xHE-AAC</button>
    </div>
    <p v-if="view === 'quality'" class="chart-note group-note">{{ group === 'aac' ? 'What a default FAAC build gives you. Any player with HE-AAC support can play it.' : 'Needs a FAAC build with encoder-usac, and players that decode xHE-AAC. Points show where an encoder has only a few bitrates.' }}</p>

    <p class="chart-hint"><i class="fa-solid fa-arrows-left-right" aria-hidden="true"></i> Drag the cyan marker to compare {{ view === 'profiles' ? 'profiles and Opus' : 'encoders' }} at any bitrate</p>

    <ul class="series-legend">
      <li v-for="series in qualitySeries" :key="series.name">
        <span class="legend-swatch" :style="{ background: series.dash ? `repeating-linear-gradient(90deg, ${series.color} 0 5px, transparent 5px 9px)` : series.color }"></span>
        {{ series.name }}
      </li>
    </ul>

    <svg ref="chartEl" class="quality-svg draggable" :class="{ dragging }" :viewBox="`0 0 ${chart.width} ${chart.height}`" role="slider" tabindex="0" :aria-label="qualityAria" aria-orientation="horizontal" :aria-valuemin="minRate" :aria-valuemax="maxRate" :aria-valuenow="selectedRate" :aria-valuetext="`${selectedRate} kbps`" @pointerdown="onDown" @pointermove="onMove" @pointerup="onUp" @pointercancel="onUp" @keydown="onKey">
      <title>Average MOS vs bitrate. Drag to choose a bitrate.</title>
      <g aria-hidden="true">
        <rect class="hit-area" :x="chart.left" :y="chart.top" :width="plotWidth" :height="plotHeight" />
        <line v-for="tick in yTicks" :key="tick" class="grid-line" :x1="chart.left" :x2="chart.width - chart.right" :y1="yFor(tick)" :y2="yFor(tick)" />
        <text v-for="tick in yTicks" :key="`y-${tick}`" class="axis-label" :x="chart.left - 10" :y="yFor(tick) + 3" text-anchor="end">{{ tick }}</text>
        <text v-for="rate in xTicks" :key="`x-${rate}`" class="axis-label" :x="xFor(rate)" :y="chart.height - 14" :text-anchor="rate === maxRate ? 'end' : 'middle'">{{ rate }}</text>
        <text class="axis-label axis-title" :x="chart.left + plotWidth / 2" :y="chart.height" text-anchor="middle">kbps · logarithmic scale</text>
        <text class="axis-label axis-title" :x="chart.left - 34" :y="chart.top - 4" text-anchor="start">MOS</text>
        <rect class="zoom-region" :x="xFor(rates[Math.max(0, selectedIndex - 2)])" :y="chart.top" :width="xFor(rates[Math.min(rates.length - 1, selectedIndex + 2)]) - xFor(rates[Math.max(0, selectedIndex - 2)])" :height="plotHeight" />
      </g>
      <g v-for="series in plottedSeries" :key="series.name" :style="{ color: series.color }" aria-hidden="true" pointer-events="none">
        <polyline :points="linePoints(series.values)" fill="none" stroke="currentColor" :stroke-width="series.name === 'FAAC' ? 3 : 2" :stroke-dasharray="series.dash || undefined" stroke-linejoin="round" stroke-linecap="round" :opacity="series.name === 'FAAC' ? 1 : 0.85" />
        <circle v-for="(value, index) in series.values" :key="index" v-show="value !== null && (index === selectedIndex || isolated(series.values, index))" :cx="xFor(rates[index])" :cy="value === null ? 0 : yFor(value)" r="4.5" fill="currentColor" stroke="var(--vp-c-bg)" stroke-width="1.5" />
      </g>
      <g aria-hidden="true" pointer-events="none">
        <line class="cursor-line" :x1="xFor(selectedRate)" :x2="xFor(selectedRate)" :y1="chart.top" :y2="chart.top + plotHeight" />
        <g :transform="`translate(${xFor(selectedRate)} ${chart.top + plotHeight})`">
          <rect class="cursor-handle" :class="{ pulse: !touched }" x="-32" y="2" width="64" height="20" rx="10" />
          <text class="cursor-text" x="0" y="16" text-anchor="middle">‹ {{ selectedRate }} ›</text>
        </g>
      </g>
    </svg>
    <p class="chart-note">Keyboard: focus the chart and use the arrow keys. The shaded region is what the magnified view shows.</p>

    <div class="detail-grid">
      <div class="detail-panel">
        <p class="zoom-title">Magnified · {{ zoom.from }}–{{ zoom.to }} kbps · y-axis {{ zoom.yMin.toFixed(zoom.decimals) }}–{{ zoom.yMax.toFixed(zoom.decimals) }}</p>
        <svg class="quality-svg" :viewBox="`0 0 ${zoom.g.width} ${zoom.g.height}`" role="img" :aria-label="`Magnified average MOS from ${zoom.from} to ${zoom.to} kbps`">
          <g aria-hidden="true">
            <line v-for="tick in zoom.ticks" :key="tick" class="grid-line" :x1="zoom.g.left" :x2="zoom.g.width - zoom.g.right" :y1="zoom.y(tick)" :y2="zoom.y(tick)" />
            <text v-for="tick in zoom.ticks" :key="`zy-${tick}`" class="axis-label" :x="zoom.g.left - 8" :y="zoom.y(tick) + 3" text-anchor="end">{{ tick.toFixed(zoom.decimals) }}</text>
            <text v-for="i in zoom.indices" :key="`zx-${i}`" class="axis-label" :x="zoom.x(rates[i])" :y="zoom.g.height - 16" :text-anchor="i === zoom.indices[0] ? 'start' : i === zoom.indices[zoom.indices.length - 1] ? 'end' : 'middle'">{{ rates[i] }}</text>
            <text class="axis-label axis-title" :x="zoom.g.width / 2" :y="zoom.g.height" text-anchor="middle">kbps · logarithmic scale</text>
            <line class="cursor-line" :x1="zoom.x(selectedRate)" :x2="zoom.x(selectedRate)" :y1="zoom.g.top" :y2="zoom.g.height - zoom.g.bottom" />
          </g>
          <g v-for="series in plottedSeries" :key="series.name" :style="{ color: series.color }">
            <polyline :points="zoomPoints(series.values)" fill="none" stroke="currentColor" :stroke-width="series.name === 'FAAC' ? 3 : 2" :stroke-dasharray="series.dash || undefined" stroke-linejoin="round" stroke-linecap="round" :opacity="series.name === 'FAAC' ? 1 : 0.85" />
            <template v-for="i in zoom.indices" :key="i">
              <circle v-if="series.values[i] !== null" :cx="zoom.x(rates[i])" :cy="zoom.y(series.values[i] as number)" :r="i === selectedIndex ? 4.5 : 3" fill="currentColor" stroke="var(--vp-c-bg)" stroke-width="1.5">
                <title>{{ series.name }} · {{ rates[i] }} kbps: {{ displayScore(series.values[i]) }} MOS</title>
              </circle>
            </template>
          </g>
        </svg>
      </div>

      <div class="detail-panel">
        <p class="zoom-title">{{ selectedRate }} kbps · bars span MOS 1.0–5.0 · best first</p>
        <div class="resource-rows">
          <div v-for="bar in bars" :key="bar.name" class="resource-row" :class="{ 'is-faac': bar.name === 'FAAC' }">
            <div class="resource-label"><span>{{ bar.name }}</span><strong>{{ displayScore(bar.value) }}<template v-if="bar.delta !== null"> ({{ bar.delta >= 0 ? '+' : '−' }}{{ Math.abs(bar.delta).toFixed(3) }})</template></strong></div>
            <div class="resource-track bar-track" aria-hidden="true"><div :style="{ width: `${bar.pct}%`, background: bar.color }"></div></div>
          </div>
        </div>
        <p class="chart-note"><template v-if="view === 'quality'">Parentheses show the gap to FAAC. </template>Near the top of the scale, compare the numbers rather than bar lengths.</p>
      </div>
    </div>

    <p class="chart-note">
      <template v-if="view === 'quality' && group === 'aac'">Each encoder is shown at its higher-scoring profile for that bitrate, so lines can mix profiles. FFmpeg used 37 kbps for the 16 and 24 kbps targets and overshot 32 by 17%.</template>
      <template v-if="view === 'profiles'">Opus is libopus 1.5.2 with variable bitrate, set to average each bitrate shown. </template>
      Bitrates are requested targets. Scores are model estimates, not listening-test results.
    </p>

  </figure>
</template>

<style scoped>
.resource-cards { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 16px; margin: 24px 0; }
.resource-cards--single { grid-template-columns: minmax(0, 1fr); }
.metric-card, .quality-chart { border: 1px solid var(--vp-c-divider); border-radius: 24px; background: linear-gradient(145deg, var(--vp-c-bg-soft), var(--vp-c-bg)); padding: 32px; }
.metric-heading { display: flex; gap: 10px; align-items: center; color: var(--audio-icon-cyan); }
.metric-heading h3 { margin: 0; font-size: 15px; color: var(--vp-c-text-1); }
.metric-value { margin-top: 22px; font-size: clamp(48px, 5vw, 68px); line-height: 1.15; letter-spacing: -2px; font-weight: 700; color: var(--audio-icon-cyan); }
.metric-value span { font-size: 15px; font-weight: 500; letter-spacing: 0; color: var(--vp-c-text-2); }
.metric-card .metric-summary { margin: 8px 0 24px; min-height: 48px; font-size: 14px; line-height: 24px; }
.resource-rows { display: grid; gap: 14px; }
.resource-label { display: flex; justify-content: space-between; gap: 8px; font-size: 12px; line-height: 20px; }
.resource-label strong { font-variant-numeric: tabular-nums; white-space: nowrap; }
.resource-track { margin-top: 5px; height: 8px; border-radius: 3px; background: rgba(148, 163, 184, 0.12); }
.resource-track > div { height: 100%; border-radius: inherit; background: #64748b; }
.is-faac .resource-label { color: var(--audio-icon-cyan); }
.is-faac .resource-track > div { background: var(--audio-icon-cyan); }
.metric-card .metric-note { margin: 22px 0 0; color: var(--vp-c-text-3); font-size: 12px; line-height: 18px; }

.quality-chart { margin: 24px 0; }
.group-toggle { display: inline-flex; flex-wrap: wrap; gap: 6px; margin: 16px 0 0; }
.group-toggle button { padding: 6px 14px; border: 1px solid var(--vp-c-divider); border-radius: 999px; font-size: 13px; font-weight: 600; color: var(--vp-c-text-2); }
.group-toggle button[aria-pressed="true"] { border-color: var(--audio-icon-cyan); color: var(--audio-icon-cyan); }
.quality-chart .group-note { margin: 10px 0 0; }
.bar-track { height: 12px; }
.draggable { cursor: ew-resize; touch-action: pan-y; user-select: none; outline-offset: 4px; }
.draggable.dragging { cursor: grabbing; }
.zoom-region { fill: rgba(103, 232, 249, 0.10); }
.hit-area { fill: transparent; }
.cursor-line { stroke: var(--vp-c-text-2); stroke-width: 1; stroke-dasharray: 3 3; }
.cursor-handle { fill: var(--audio-icon-cyan); }
.chart-hint { margin: 10px 0 0; font-size: 13px; font-weight: 600; color: var(--audio-icon-cyan); }
.cursor-handle.pulse { animation: handle-pulse 1.6s ease-in-out infinite; transform-box: fill-box; transform-origin: center; }
@keyframes handle-pulse { 0%, 100% { opacity: 1; transform: scale(1); } 50% { opacity: 0.75; transform: scale(1.12); } }
@media (prefers-reduced-motion: reduce) { .cursor-handle.pulse { animation: none; } }
.cursor-text { fill: #0b1220; font-size: 11px; font-weight: 700; font-variant-numeric: tabular-nums; }
.detail-grid { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 24px; margin-top: 16px; padding-top: 16px; border-top: 1px solid var(--vp-c-divider); }
.detail-panel .resource-rows { margin-top: 12px; }
.is-faac .resource-label span { font-weight: 700; }
.quality-chart figcaption { font-weight: 600; font-size: 17px; }
.series-legend { display: flex; flex-wrap: wrap; gap: 6px 18px; margin: 16px 0 4px; padding: 0; list-style: none; font-size: 12px; color: var(--vp-c-text-2); }
.series-legend li { display: flex; align-items: center; gap: 7px; margin: 0; }
.legend-swatch { display: inline-block; width: 20px; height: 3px; border-radius: 2px; }
.quality-svg { display: block; width: 100%; height: auto; overflow: visible; }
.axis-label { fill: var(--vp-c-text-3); font-size: 10px; font-variant-numeric: tabular-nums; }
.axis-title { fill: var(--vp-c-text-2); font-size: 10px; }
.grid-line { stroke: var(--vp-c-divider); stroke-width: 1; }
.quality-chart .chart-note { font-size: 12px; line-height: 20px; color: var(--vp-c-text-2); margin: 12px 0; }
.zoom-title { font-size: 13px; font-weight: 600; color: var(--vp-c-text-2); margin: 0 0 8px; }
@media (max-width: 640px) {
  .detail-grid { grid-template-columns: 1fr; }
  .resource-cards { grid-template-columns: 1fr; }
  .metric-card, .quality-chart { padding: 18px; }
  .metric-card .metric-summary { min-height: 0; }
  .axis-label { font-size: 9px; }
}
</style>
