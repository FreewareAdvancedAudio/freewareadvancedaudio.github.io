// Smoke-test the FAAD decode worker against the demo song, using the real
// generated WASM artifacts. Run with: node scripts/test-wasm-decoder.cjs docs/public/wasm
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const vm = require('node:vm');

async function main() {
  const wasmDir = path.resolve(process.argv[2] || 'docs/public/wasm');
  const songPath = path.resolve(__dirname, '../vendor/faac-media/audio/songs/pipeline-tighter/pipeline-tighter.m4a');
  if (!fs.existsSync(songPath)) {
    console.log('Demo song not available; skipping FAAD decoder smoke test.');
    return;
  }
  const outputDir = fs.mkdtempSync(path.join(os.tmpdir(), 'faad-wasm-smoke-'));
  // Emscripten emits CommonJS; isolate it from this site's type: module package.
  const modulePath = path.join(outputDir, 'faad.cjs');
  fs.copyFileSync(path.join(wasmDir, 'faad.js'), modulePath);
  fs.copyFileSync(path.join(wasmDir, 'faad.wasm'), path.join(outputDir, 'faad.wasm'));
  const createModule = require(modulePath);
  const wasmBinary = fs.readFileSync(path.join(wasmDir, 'faad.wasm'));
  const workerSource = fs.readFileSync(path.join(__dirname, '../docs/public/wasm/faad-worker.js'), 'utf8');
  const messages = [];
  let imported;
  let modulePromise;
  const self = {
    location: { href: 'https://example.test/fork/wasm/faad-worker.js' },
    postMessage(message) { messages.push(message); },
  };
  const context = vm.createContext({
    self, URL, Float32Array,
    setTimeout, clearTimeout,
    importScripts(url) {
      imported = url;
      self.FAADModule = () => {
        modulePromise ||= createModule({ wasmBinary });
        return modulePromise;
      };
    },
  });
  vm.runInContext(workerSource, context);

  const fileBytes = fs.readFileSync(songPath);
  await self.onmessage({ data: { fileBytes: fileBytes.buffer.slice(fileBytes.byteOffset, fileBytes.byteOffset + fileBytes.byteLength) } });
  assert.equal(imported, 'https://example.test/fork/wasm/faad.js');
  const error = messages.find(message => message.type === 'error');
  assert.equal(error, undefined, error ? error.message : 'Worker reported no error');
  const result = messages.find(message => message.type === 'complete');
  assert.ok(result, 'Worker must complete decoding');
  assert.ok(result.channels >= 1 && result.channels <= 2, `Expected 1-2 channels, got ${result.channels}`);
  assert.ok([44100, 48000].includes(result.sampleRate), `Expected a common sample rate, got ${result.sampleRate}`);
  const pcm = new Float32Array(result.pcmBuffer);
  assert.ok(pcm.length > 0, 'Decoded PCM must not be empty');
  let peak = 0;
  for (let i = 0; i < pcm.length; i++) peak = Math.max(peak, Math.abs(pcm[i]));
  assert.ok(peak > 0 && peak <= 1.5, `Peak must be within unity full scale, got ${peak}`);
  console.log(`FAAD decoder smoke test passed: ${result.channels} ch, ${result.sampleRate} Hz, ${pcm.length / result.channels} samples, peak ${peak.toFixed(3)}`);
}

main();