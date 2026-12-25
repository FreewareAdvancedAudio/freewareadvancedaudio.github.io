# Multi-stage Dockerfile for the FAAC WebAssembly encoder and website
FROM emscripten/emsdk:6.0.13 AS builder

WORKDIR /build

# Install build dependencies and modern Meson via pip
RUN apt-get update && apt-get install -y --no-install-recommends \
    git ninja-build cmake nodejs npm python3-pip python3-setuptools \
    && pip3 install --no-cache-dir --break-system-packages meson \
    && rm -rf /var/lib/apt/lists/*

# Copy FAAC git submodule repository
COPY vendor/faac /build/faac_src

# Create Meson cross file for Emscripten FAAC build with cpu_family
RUN echo "[binaries]" > /build/emscripten.cross && \
    echo "c = 'emcc'" >> /build/emscripten.cross && \
    echo "cpp = 'em++'" >> /build/emscripten.cross && \
    echo "ar = 'emar'" >> /build/emscripten.cross && \
    echo "strip = 'emstrip'" >> /build/emscripten.cross && \
    echo "[host_machine]" >> /build/emscripten.cross && \
    echo "system = 'emscripten'" >> /build/emscripten.cross && \
    echo "cpu_family = 'wasm32'" >> /build/emscripten.cross && \
    echo "cpu = 'wasm32'" >> /build/emscripten.cross && \
    echo "endian = 'little'" >> /build/emscripten.cross && \
    echo "[built-in options]" >> /build/emscripten.cross && \
    echo "c_args = ['-msimd128']" >> /build/emscripten.cross

# Build libfaac WASM
RUN cd /build/faac_src && \
    meson setup build_wasm --cross-file /build/emscripten.cross \
      -Ddefault_library=static -Ddecoder=false -Dfrontend=false && \
    ninja -C build_wasm libfaac/libfaac.a libfaam/libfaam.a libfaar/libfaar.a

# Build libfaad WASM (decoder module for the playground's FAAD decode option)
RUN cd /build/faac_src && \
    meson setup build_wasm_dec --cross-file /build/emscripten.cross \
      -Ddefault_library=static -Ddecoder=true -Dfrontend=false -Dencoder=false && \
    ninja -C build_wasm_dec libfaad/libfaad3.a libfaam/libfaam.a

COPY scripts/wasm-api.c /build/wasm-api.c
COPY scripts/wasm-decoder.c /build/wasm-decoder.c

# Compile Emscripten JS/WASM FAAC output module
RUN mkdir -p /build/out_wasm && \
    LIBS=$(find /build/faac_src/build_wasm -name "*.a" | sort | tr '\n' ' ') && \
    emcc -O2 -msimd128 /build/wasm-api.c \
      /build/faac_src/frontend/mp4write.c \
      /build/faac_src/frontend/cli_io.c \
      -Wl,--start-group $LIBS -Wl,--end-group \
      -I/build/faac_src -I/build/faac_src/include -I/build/faac_src/frontend -I/build/faac_src/common \
      -s EXPORTED_FUNCTIONS='["_wasm_converter_open","_wasm_converter_object_type","_wasm_converter_frame_samples","_wasm_converter_rate_control","_wasm_converter_bit_rate","_wasm_converter_quant_quality","_wasm_converter_sample_rate","_wasm_converter_encoder_name","_wasm_converter_read_tags","_wasm_converter_input","_wasm_converter_encode","_wasm_converter_finish","_wasm_converter_close","_wasm_converter_error","_wasm_converter_version","_malloc","_free"]' \
      -s EXPORTED_RUNTIME_METHODS='["ccall","cwrap","getValue","setValue","FS","UTF8ToString","stringToUTF8","addFunction","removeFunction","HEAP16","HEAPF32","HEAPU8"]' \
      -s ALLOW_MEMORY_GROWTH=1 \
      -s ALLOW_TABLE_GROWTH=1 \
      -s FORCE_FILESYSTEM=1 \
      -s MODULARIZE=1 -s EXPORT_NAME="FAACModule" \
      -o /build/out_wasm/faac.js

# Compile Emscripten JS/WASM FAAD decoder module
RUN mkdir -p /build/out_wasm && \
    DECLIBS=$(find /build/faac_src/build_wasm_dec -name "*.a" | sort | tr '\n' ' ') && \
    emcc -O2 -msimd128 /build/wasm-decoder.c /build/faac_src/frontend/encoder_quirks.c \
      -Wl,--start-group $DECLIBS -Wl,--end-group \
      -I/build/faac_src -I/build/faac_src/include -I/build/faac_src/frontend -I/build/faac_src/common \
      -s EXPORTED_FUNCTIONS='["_wasm_decoder_open","_wasm_decoder_close","_wasm_decoder_decode","_wasm_decoder_done","_wasm_decoder_object_type","_wasm_decoder_sample_rate","_wasm_decoder_channels","_wasm_decoder_frame_samples","_wasm_decoder_max_output_bytes","_wasm_decoder_error","_wasm_decoder_version","_malloc","_free"]' \
      -s EXPORTED_RUNTIME_METHODS='["ccall","cwrap","getValue","setValue","UTF8ToString","stringToUTF8","HEAPU8","HEAPF32"]' \
      -s ALLOW_MEMORY_GROWTH=1 \
      -s ALLOW_TABLE_GROWTH=1 \
      -s MODULARIZE=1 -s EXPORT_NAME="FAADModule" \
      -o /build/out_wasm/faad.js

# Development stage
FROM node:24-slim AS app

WORKDIR /app

# Copy package definition and install dependencies
COPY package*.json ./
RUN npm ci || npm install

# Copy application source
COPY . .

# Copy compiled WASM assets from builder stage
COPY --from=builder /build/out_wasm/ /app/docs/public/wasm/
# Keep a copy outside the bind-mounted source tree so Docker Compose development
# can restore the generated assets when the repository mount hides docs/public.
COPY --from=builder /build/out_wasm/ /opt/faac-wasm/

# Demo song from the faac-media submodule, served at /media/. Also kept outside
# the bind-mounted tree so development can restore it.
RUN mkdir -p /app/docs/public/media /opt/media && \
    cp vendor/faac-media/audio/songs/pipeline-tighter/pipeline-tighter.m4a /app/docs/public/media/ && \
    cp vendor/faac-media/audio/songs/pipeline-tighter/pipeline-tighter.m4a /opt/media/

EXPOSE 5173 4173

CMD ["sh", "-lc", "mkdir -p docs/public/media && cp /opt/faac-wasm/* docs/public/wasm/ && cp /opt/media/* docs/public/media/ && exec npm run docs:dev -- --host 0.0.0.0"]

# Static site builder stage for production deployment
FROM app AS site-builder

ARG SITE_BASE_PATH=/
ARG SITE_ORIGIN=https://freewareadvancedaudio.github.io
ENV SITE_BASE_PATH=$SITE_BASE_PATH SITE_ORIGIN=$SITE_ORIGIN

RUN node scripts/test-wasm-converter.cjs docs/public/wasm && node scripts/test-wasm-decoder.cjs docs/public/wasm && npm test && npm run docs:build
