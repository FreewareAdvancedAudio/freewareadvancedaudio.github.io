---
title: "FAAC vs FDK-AAC: AAC Speed, Quality, Size"
description: "FAAC and FAAD3 benchmarked against FDK-AAC, Apple, FFmpeg, exhale and Ittiam: AAC and xHE-AAC quality from 16 to 320 kbps, speed, memory and library size."
---

# FAAC & FAAD vs FDK-AAC: Speed, Quality, and Build Size

**Short answer:** FAAC and FAAD3 are the fastest AAC encoder and decoder tested in every profile. FAAC also has the highest objective quality at 48 kHz stereo at all but the top bitrates, where the best encoders are effectively tied.

| Your question | Go to |
| :--- | :--- |
| Which encoder sounds best at my bitrate? | [Encoder quality](#aac-encoder-quality) |
| Is xHE-AAC worth it? | [xHE-AAC quality](#xhe-aac-quality) |
| How fast is it, and how much memory does it take? | [Encoder speed](#aac-encoder-speed-memory-and-bitrate-accuracy), [decoder speed](#aac-decoder-quality-and-speed) |
| Will other decoders play my files? | [Who plays whose files](#who-plays-whose-files) |
| How big is the library? | [Library size](#aac-library-size-faac-and-faad3-vs-fdk-aac), [AAC on ESP32](/docs/esp32-aac) |
| Which profile, license or patents? | [Comparison](/docs/comparison) |

**Who ran this:** the FAAC project, with its own [benchmark suite](https://github.com/nschimme/faac-benchmark). Read the results with that in mind.

- **Build:** FAAC 3.2, on a MacBook Pro (M1 Pro, 10 cores, 32 GB) with macOS 27.2.1, December 2026.
- **Options:** HE-AAC v2 and xHE-AAC encoding were turned on (`encoder-ps`, `encoder-usac`). A default build encodes AAC-LC and HE-AAC v1.
- **Scores:** MOS from 1.0 (poor) to 5.0 (transparent), estimated by software. They are not listening tests.
- **Full data:** the [3.2 leaderboard](https://github.com/nschimme/faac-benchmark/discussions/142).

## AAC encoder quality: FAAC vs FDK-AAC, Apple AAC, FFmpeg, and Ittiam {#aac-encoder-quality data-icon="chart-line"}

<BenchmarkShowcase view="quality" />

With AAC-LC and HE-AAC v1, which a default build encodes and nearly every player supports:

- **48 kHz stereo:** FAAC scores highest at every bitrate but 192 and 320 kbps. Apple leads there by at most 0.003 MOS, which is negligible.
- **32 to 96 kbps:** the HE-AAC encoders stay within about 0.15 MOS of FAAC. FFmpeg has no HE-AAC and trails well behind through 48 kbps.
- **24 kHz mono speech:** FAAC's AAC-LC leads by about 0.3 MOS at 28 and 32 kbps (4.662 and 4.724, against 4.337 and 4.414 for Ittiam). FFmpeg scores 4.320 and 4.434, using over a third less than the requested bitrate.

How much more bitrate the others need for the same score as FAAC (BD-rate):

| Encoder | AAC-LC | HE-AAC v1 | xHE-AAC |
| :--- | ---: | ---: | ---: |
| FDK-AAC | +25% | +7% | +21% (Android version) |
| Apple AAC | +2% | +12% | – |
| FFmpeg AAC | +18% | – | – |
| Ittiam AAC | +15% | +11% | – |
| exhale | – | – | +10% |

Each figure covers only the bitrates where that profile is the best choice.

### xHE-AAC quality {#xhe-aac-quality}

xHE-AAC gains most at low bitrates and almost nothing from 160 kbps up. Average MOS at 48 kHz stereo:

| Bitrate | FAAC xHE-AAC | FAAC default build | FDK (Android) xHE-AAC | exhale |
| ---: | ---: | ---: | ---: | ---: |
| 16 kbps | **3.321** | 2.914 | 3.162 | – |
| 24 kbps | **3.821** | 3.475 | 3.541 | – |
| 32 kbps | **4.163** | 3.846 | 3.677 | – |
| 48 kbps | **4.479** | 4.351 | 4.338 | 4.338 |
| 64 kbps | **4.647** | 4.574 | 4.565 | 4.544 |
| 96 kbps | **4.781** | 4.760 | 4.745 | 4.745 |
| 128 kbps | **4.884** | 4.868 | 4.842 | 4.849 |

Where others do better:

- **exhale** leads on mono speech (4.191 against 4.155 at 16 kHz and 20 kbps) and on 32 kHz stereo at 48 and 64 kbps. It has presets instead of exact bitrates.
- **FDK (Android)** has less pre-echo on sharp attacks, although its average scores are lower.
- **Against our own profiles**, FAAC's xHE-AAC keeps the stereo image closest to the original at every bitrate. AAC-LC has less pre-echo at most bitrates.

See [how to encode xHE-AAC](/docs/faac#encode-xhe-aac), and [what players and patents mean for you](/docs/comparison#opus-xhe-aac-and-other-alternatives).

## AAC encoder speed, memory and bitrate accuracy {data-icon="gauge-high"}

<BenchmarkShowcase view="resources" />

Speed in times real time, per profile:

| Encoder | AAC-LC | HE-AAC v1 | HE-AAC v2 | xHE-AAC | Bitrate error | Peak RAM |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: |
| **FAAC** | **764×** | **831×** | **557×** | **647×** | **0.2%** | **2.4 MB** |
| FDK-AAC | 322× | 108× | 154× | – | 1.1% | 9.3 MB |
| FDK (Android) | – | – | – | 53× | 3.1% | 22.3 MB |
| Apple AAC | 188× | 168× | 197× | – | 1.0% | 9.3 MB |
| Ittiam AAC | 154× | 53× | 79× | 24× | 1.0% | 61.0 MB |
| FFmpeg AAC | 93× | – | – | – | 16.1% | 17.3 MB |
| exhale | – | – | – | 23× | 4.9% | 9.3 MB |

- **Against FDK-AAC**, FAAC encodes 2.4× as fast in AAC-LC, 7.7× in HE-AAC v1 and 3.6× in HE-AAC v2.
- **In xHE-AAC**, it is 12× as fast as FDK's Android encoder and 28× as fast as exhale.
- **FFmpeg** misses low targets by a lot: it used 37 kbps when asked for 16 in stereo, and a third less than asked for mono speech.

## AAC decoder quality and speed {data-icon="headphones"}

<BenchmarkShowcase view="decoder" />

All decoders got the same 39,804 files. A file counts as played correctly when all audio is there, in all channels, and it does not score clearly below the other decoders.

| Decoder | Played correctly | AAC-LC | HE-AAC v1 | HE-AAC v2 | xHE-AAC | Peak RAM | Damaged files |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | :--- |
| **FAAD3** | **100.0%** | **2,675×** | **980×** | **907×** | **612×** | 2.8 MB | OK |
| Apple AAC | **100.0%** | 1,329× | 805× | 847× | 355× | 8.2 MB | OK |
| FDK-AAC | **100.0%** | 1,190× | 429× | 372× | 273× | 5.8 MB | 38 runaways |
| Ittiam AAC | 94.8% | 206× | 34× | 43× | 61× | 25.6 MB | 943 crashes |
| FFmpeg AAC | 85.8% | 646× | 535× | 525× | 248× | 16.0 MB | OK |
| Helix AAC | 61.4% | 1,117× | 276× | – | – | **1.9 MB** | OK |

- **Speed:** FAAD3 is 2.2 to 2.4× as fast as FDK-AAC in every profile.
- **Quality:** FAAD3, Apple and FDK-AAC sound the same on files they all play.
- **Helix** plays HE-AAC v2 as mono, as it has no Parametric Stereo. Most of its failures are those files.

### Who plays whose files

At least 99% of the AAC-LC and HE-AAC files from FAAC play in every decoder tested, except HE-AAC v2 in Helix. xHE-AAC is where compatibility differs:

| xHE-AAC files from | FAAD3 | Apple | FDK-AAC | Ittiam | FFmpeg 9.1 |
| :--- | ---: | ---: | ---: | ---: | ---: |
| FAAC | all | all | all | 99% | 43% |
| FDK (Android) | all | all | all | all | 19% |
| exhale | all | all | all | 39% | 98% |

**FFmpeg does not decode the speech mode of FAAC's xHE-AAC**, which mono speech at up to 32 kbps uses. For players built on FFmpeg's own decoder, use AAC-LC or HE-AAC v1 for speech.

## AAC library size: FAAC and FAAD3 vs FDK-AAC {data-icon="microchip"}

Code and constant data of the whole library, with every profile it supports:

| Library | Size | Includes |
| :--- | ---: | :--- |
| FAAC + FAAD3 | 595 KB (239 + 356) | AAC-LC, HE-AAC v1 and v2, xHE-AAC, both ways |
| FDK-AAC | 940.5 KB | Encoder and decoder; no xHE-AAC encoder |
| FFmpeg AAC | 393.6 KB (154.5 + 239.1) | AAC-LC encoder; AAC decoder |
| Ittiam AAC | about 3.7 MB (1.8 + 1.9) | Encoder and decoder |
| exhale | 195.0 KB | xHE-AAC encoder only |
| Helix AAC | 120.4 KB | AAC-LC and HE-AAC v1 decoder only |

FAAC and FAAD3 together are over a third smaller than FDK-AAC, and xHE-AAC is more than half of that size. Without it, on Linux arm64 with GCC 13:

- **Encoder:** about 100 KB instead of 231 KB. Leaving it out is the default.
- **Decoder:** about 144 KB instead of 341 KB, with `-Ddecoder-usac=false`.

You can also leave out HE-AAC, DAB or DRC. On an ESP32-S3 that brings the decoder [down to tens of kilobytes](/docs/esp32-aac#trim-the-build). Apple's codec is part of the operating system and has no comparable size.

## How the measurements are made {data-icon="flask"}

- **Quality:** ViSQOL scores speech and Zimtohrli scores music, each against the source. The 30 scenarios cover mono speech, stereo music and 5.1. [Test with your own ears](/docs/listening) before you rely on them.
- **Bitrate:** charts and tables use the requested bitrate.
- **Speed:** audio duration divided by processing time, on the clips that all encoders or decoders of a profile handled. Decoders were timed while other jobs ran.
- **Size:** `.text`, `.rodata` and `.data` of the library, not the installed package.

These figures are for one machine. Measure your own build on your target device. Definitions are in the [benchmark docs](https://github.com/nschimme/faac-benchmark/blob/master/docs/metrics.md), with the [test scenarios](https://github.com/nschimme/faac-benchmark/blob/master/docs/benchmarking.md).

## Tested versions {data-icon="flask"}

| Implementation | Version | Tested as |
| :--- | :--- | :--- |
| FAAC / FAAD3 | 3.2, with `encoder-ps` and `encoder-usac` | Encoder / decoder |
| FDK-AAC | fdkaac 1.0.9 (encoder), FDK AAC 2.0.0 (decoder) | Encoder / decoder |
| FDK (Android) | AOSP, August 2026 | xHE-AAC encoder |
| Apple AAC | 27.2.1 | Encoder / decoder |
| FFmpeg AAC | 9.1, experimental NMR coder | Encoder / decoder |
| Ittiam AAC (libxaac) | 0.1.14 | Encoder / decoder |
| exhale | 1.2.2 | xHE-AAC encoder |
| Helix AAC | 1.0 | Decoder |

FAAC was measured on December 30 and 31, 2026, shortly before the release, and the other encoders on December 28. The released code gave the same audio in our checks. FAAC, FDK-AAC and FFmpeg completed all 30 scenarios, Apple 29, and Ittiam and FDK (Android) 28 each, without 5.1. exhale completed 21.

**Next:** [choose an encoder or decoder](/docs/comparison), or [test audible quality](/docs/listening).
