/*
 * FAAD WebAssembly Worker
 * Copyright (C) 2026 Nils Schimmelmann
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

self.onmessage = async function(e) {
  const { fileBytes } = e.data;
  self.postMessage({ type: 'progress', progress: 0, status: 'Initializing FAAD decoder...' });

  try {
    if (!self.FAADModule) {
      importScripts(new URL('faad.js', self.location.href).href);
    }
    const faad = await self.FAADModule();
    const NEED_MORE_DATA = -5; // FAAD_ERR_NEED_MORE_DATA
    function check(status, operation) {
      if (status !== 0) {
        throw new Error(operation + ': ' + faad.UTF8ToString(faad._wasm_decoder_error(status)));
      }
    }
    const input = new Uint8Array(fileBytes);
    if (!input.length) throw new Error('The input file is empty.');

    let inputPtr = 0;
    let scratchPtr = 0;
    let session = 0;
    let outPtr = 0;
    try {
      // The session reads from this buffer, so it must outlive the session.
      inputPtr = faad._malloc(input.length);
      scratchPtr = faad._malloc(4);
      if (!inputPtr || !scratchPtr) throw new Error('Not enough memory to decode this file.');
      faad.HEAPU8.set(input, inputPtr);

      session = faad._wasm_decoder_open(inputPtr, input.length, scratchPtr);
      check(faad.getValue(scratchPtr, 'i32'), 'Opening decoder');
      if (!session) throw new Error('The decoder could not be initialized.');

      // Lifetime capacity: covers implicit SBR/PS found after the first frame.
      const outCapacity = faad._wasm_decoder_max_output_bytes(session);
      outPtr = faad._malloc(outCapacity);
      if (!outPtr) throw new Error('Not enough memory to decode this file.');

      const chunks = [];
      let totalSamples = 0;
      let channels = 0;
      let sampleRate = 0;
      // The container does not expose a frame count, so progress approaches 95%.
      let frames = 0;
      let lastProgress = 0;
      while (true) {
        const status = faad._wasm_decoder_decode(session, outPtr, outCapacity, scratchPtr);
        // A truncated final ADTS frame ends the stream; keep what was decoded.
        if (status === NEED_MORE_DATA && totalSamples) break;
        check(status, 'Decoding audio');
        if (faad._wasm_decoder_done(session)) break;

        const written = faad.getValue(scratchPtr, 'i32');
        if (written) {
          const frameChannels = faad._wasm_decoder_channels(session);
          const frameRate = faad._wasm_decoder_sample_rate(session);
          if (!chunks.length) {
            channels = frameChannels;
            sampleRate = frameRate;
          } else if (frameChannels !== channels || frameRate !== sampleRate) {
            throw new Error('The audio format changes partway through this file.');
          }
          // Re-read HEAPF32 each time: memory growth replaces the view.
          const chunk = faad.HEAPF32.slice(outPtr / 4, (outPtr + written) / 4);
          chunks.push(chunk);
          totalSamples += chunk.length;
        }
        frames++;
        const progress = Math.floor(95 * (1 - Math.exp(-frames / 4000)));
        if (progress > lastProgress) {
          self.postMessage({ type: 'progress', progress, status: 'Decoding with FAAD...' });
          lastProgress = progress;
        }
      }
      if (!totalSamples) throw new Error('FAAD decoding produced no audio.');

      const pcm = new Float32Array(totalSamples);
      let offset = 0;
      for (const chunk of chunks) {
        pcm.set(chunk, offset);
        offset += chunk.length;
      }
      self.postMessage({ type: 'complete', pcmBuffer: pcm.buffer, channels, sampleRate,
        objectType: faad._wasm_decoder_object_type(session),
        version: faad.UTF8ToString(faad._wasm_decoder_version()) }, [pcm.buffer]);
    } finally {
      if (session) faad._wasm_decoder_close(session);
      faad._free(outPtr);
      faad._free(scratchPtr);
      faad._free(inputPtr);
    }
  } catch (err) {
    let message = err.message || 'Decoding failed';
    const normalizedMessage = message.toLowerCase();
    if (normalizedMessage.includes('importscripts') || normalizedMessage.includes('failed to load')) {
      message = 'The decoder module could not load. Check that faad.js and faad.wasm are available beside the worker, then reload. (' + message + ')';
    }
    self.postMessage({ type: 'error', message });
  }
};
