---
title: FAAC AAC Encoder Library Overview
description: FAAC is an LGPL v2.1+ AAC encoder in C for AAC-LC and HE-AAC v1, with HE-AAC v2 and xHE-AAC as build options. Library and CLI, supported output, benchmarks.
---

# FAAC AAC Encoder and C Library

**FAAC (Freeware Advanced Audio Coder)** encodes PCM audio as MPEG-2 or MPEG-4 AAC. Use the C library to add encoding to an application, or use the `faac` command-line tool for file conversion. Both are licensed under **LGPL v2.1 or later**.

## AAC encoding capabilities

| Profile | Build | Input | Good for |
| :--- | :--- | :--- | :--- |
| **AAC-LC** | Default | Mono to 7.1 and 5.1.2 | Music from 128 kbps; plays anywhere |
| **HE-AAC v1** | Default | Mono to 7.1 | Stereo at 24–96 kbps |
| **HE-AAC v2** (SBR plus Parametric Stereo) | `-Dencoder-ps=true` | Stereo, 32 kHz and up | Stereo at about 16 kbps |
| **xHE-AAC (USAC)** | `-Dencoder-usac=true` | Mono and stereo | Speech and music at the lowest bitrates |

FAAC picks between AAC-LC and HE-AAC v1 by itself. You ask for the other two. The library accepts PCM and returns AAC access units for an application to mux into its container. The `faac` tool converts files and writes M4A.

### Encode xHE-AAC {#encode-xhe-aac}

xHE-AAC sounds better than HE-AAC at low bitrates, and has a speech mode for mono voice. It is not in the default build:

```sh
meson setup build -Dencoder-usac=true
meson compile -C build

# Stereo music at 32 kbps
./build/frontend/faac --profile xhe-aac -b 32 -o music.m4a music.wav

# Mono speech at 16 kbps; use 16 or 24 kHz input to get the speech mode
./build/frontend/faac --profile xhe-aac -b 16 -o speech.m4a speech.wav
```

Before you use it:

- **Players:** `faad`, Apple's decoder and FDK-AAC play it. FFmpeg 9.1 does not play the speech mode, so use AAC-LC or HE-AAC v1 for speech if your listeners' players rely on it.
- **Output:** MP4 or raw frames only. ADTS (`.aac`) cannot carry it.
- **Patents:** products may need a [license](/docs/comparison#patent-status-by-aac-profile).
- **Loudness:** `--drc music` or `--drc speech` stores the loudness and lets players even it out.

See [how it scores](/docs/aac-benchmark#xhe-aac-quality) against HE-AAC and other xHE-AAC encoders.

## Choose how to use FAAC

| If you want to… | Go to… |
| :--- | :--- |
| Convert audio files from a terminal | [FAAC command-line manual](/docs/faac-cli) |
| Embed AAC encoding in a C application | [libfaac C API reference](/docs/libfaac) |
| Build FAAC from source | [Installation guide](/docs/install) |
| Try encoding without installing software | [Browser converter](/playground) |

## Evaluate quality and resource use

Published results compare FAAC with other AAC encoders for quality, throughput, memory use, and whole-library build size. FAAC is also configurable at build time, so you can ship only the features you need. Results depend on the tested build and hardware; objective quality scores are not listening-test results. See the [benchmark methods, results, and tested builds](/docs/aac-benchmark).

For ESP32-class encoding, see [AAC on ESP32](/docs/esp32-aac). For profile support, competing implementations, and licensing context, see the [encoder comparison](/docs/comparison).
