---
title: "Audio Codec Comparison: FAAC vs FDK-AAC, Opus, FLAC, MP3"
description: "FAAC vs FDK-AAC, Opus, FLAC, MP3 and xHE-AAC compared by use case, bitrate, patent status and license. Pick the right audio encoder or decoder."
pageClass: comparison-page
titleTemplate: false
---

# Choose an Audio Encoder or Decoder

Find the right codec for your job, with its patent status. FAAC (AAC encoder) and FAAD3 (AAC decoder) are valid choices for some jobs, not all; this page says which.

The FAAC project wrote this page and ran the [benchmark](/docs/aac-benchmark) it cites.

## Which format do I need? {data-icon="compass"}

| You need | Use | Patents |
| :--- | :--- | :--- |
| Lossless archive or masters | **[FLAC](https://xiph.org/flac/)**; ALAC if Apple-only | FLAC: royalty-free. ALAC: [Apache 2.0 source](https://macosforge.github.io/alac/). |
| Music or general audio that plays on any device | **[AAC](#aac-encoder-and-decoder-choices)** | LC and HE-AAC v1 expired |
| Voice calls, WebRTC, or a player you control | **[Opus](#opus-xhe-aac-and-other-alternatives)**, which is built for low delay | Royalty-free grants |
| MP3-only hardware | **[LAME](https://lame.sourceforge.io/)** | Expired; licensing ended 2017 |
| Speech or music at 12–48 kbps, on players you have checked | **[xHE-AAC](#opus-xhe-aac-and-other-alternatives)**: the best AAC at these rates | Licensed, to 2036 |
| DAB+ digital radio reception | **HE-AAC v2**, decoded with **[FAAD3](/docs/faad)** | Parametric Stereo to 2030 |
| DRM digital radio reception | **HE-AAC or xHE-AAC**, decoded with **[FDK-AAC](https://github.com/mstorsjo/fdk-aac)** | HE-AAC v2 to 2030; xHE-AAC to 2036 |

**Software license and patents are separate questions.** The LGPL covers copyright, not patents. See [patent status](#patent-status-by-aac-profile).

- **Encoding for a patent-averse product:** use AAC-LC or HE-AAC v1 (FAAC is LGPL v2.1+), Opus or FLAC. Skip HE-AAC v2 until its patents expire in 2030, and xHE-AAC until 2036.
- **Decoding for one:** the default FAAD3 build includes both. `-Ddecoder-usac=false` leaves out xHE-AAC, and `-Ddecoder-ps=false` leaves out Parametric Stereo, so HE-AAC v2 streams play as mono ([build options](/docs/esp32-aac#trim-the-build)).

## AAC encoder and decoder choices {data-icon="music"}

### Which AAC profile at which bitrate? {#which-aac-profile-at-which-bitrate}

| Bitrate (stereo) | Best choice that plays nearly anywhere | Encoders | Patents |
| :--- | :--- | :--- | :--- |
| 128 kbps and up | **AAC-LC** | FAAC, FDK-AAC, Apple, Ittiam, FFmpeg `aac` | Expired |
| 24–96 kbps | **HE-AAC v1** | FAAC, FDK-AAC, Apple, Ittiam. Not FFmpeg `aac`. | Expired |
| 16 kbps (up to 24 with FDK-AAC, Apple and Ittiam) | **HE-AAC v2** | FDK-AAC, Apple, Ittiam, or FAAC with `encoder-ps` (off by default) | Parametric Stereo to 2030 |

**xHE-AAC (USAC)** scores higher than all of these at low bitrates, if your players support it and its [patent license](#patent-status-by-aac-profile) is not a problem. For FAAC, the gain is 0.3 to 0.4 MOS at 16–32 kbps, 0.07 at 64 kbps, and next to nothing from 128 kbps up.

<BenchmarkShowcase view="profiles" />

Crossovers vary by encoder, sample rate and content. The [benchmark](/docs/aac-benchmark) has the other encoders, the method and its limits. Test your own audio with the [browser converter](/playground) or the [listening guide](/docs/listening).

### Which AAC encoder? {#choose-an-aac-encoder-for-your-application}

| Where you encode | Use |
| :--- | :--- |
| A C application or embedded device | **[FAAC](/docs/faac)**: small, no dependencies, real time on an ESP32 ([AAC on ESP32](/docs/esp32-aac)) |
| Inside FFmpeg | **`libfdk_aac`** (non-free build) or **`aac_at`** (macOS) for HE-AAC. Native `aac` is LC only. For FAAC, pipe to the `faac` CLI. |
| A terminal | **`faac`** ([CLI guide](/docs/faac-cli)), FFmpeg, or **[qaac](https://github.com/nu774/qaac)** (also encodes ALAC; needs Apple's libraries for AAC). No install: the [browser converter](/playground). |
| An Apple-platform app | **AudioToolbox** |
| An Android app | **[MediaCodec](https://developer.android.com/media/platform/supported-formats)**: AAC-LC, and HE-AAC v1 from Android 4.1 |
| Low-delay AAC (LD, ELD) | **FDK-AAC**, AudioToolbox, libxaac, or MediaCodec (ELD only). Not FAAC. |
| xHE-AAC (USAC) | **[FAAC](/docs/faac#encode-xhe-aac)** built with `encoder-usac`, for speed and exact bitrates. **[exhale](https://gitlab.com/ecodis/exhale)** scores higher on mono speech, but is much slower and has presets only. [Patents](#patent-status-by-aac-profile) apply to both. |

### Which AAC decoder? {#aac-decoder-choices}

| Where you decode | Use |
| :--- | :--- |
| Microcontroller with an FPU (ESP32-S3, classic ESP32) | **[FAAD3](/docs/faad)**: AAC-LC, HE-AAC and xHE-AAC in real time ([speeds and RAM](/docs/esp32-aac)) |
| Microcontroller without an FPU (ESP32-C6, ESP8266) | **[Helix](https://github.com/earlephilhower/ESP8266Audio/blob/master/src/libhelix-aac/aacdec.c)** for AAC-LC and HE-AAC v1 (AAC-LC only on the ESP8266). On the C6, FAAD3 is fast enough for mono AAC-LC voice, but not for stereo music. |
| DAB+ radio ([HE-AAC v2](https://www.worlddab.org/glossary)) | **FAAD3** decodes DAB+'s 960-sample frames in its default build (`decoder-dab`; [libfaad reference](/docs/libfaad)). |
| DRM radio (HE-AAC or xHE-AAC) | **FDK-AAC**, the only listed decoder with DRM and DRM+ audio transport. Not FAAD3. |
| An Apple-platform app | **AudioToolbox** |
| An Android app | **[MediaCodec](https://developer.android.com/media/platform/supported-formats)**: AAC-LC and HE-AAC, and xHE-AAC from Android 9 |
| Desktop or an existing framework | **FAAD3**, or the framework's own decoder, such as FFmpeg's |

A radio receiver also needs demodulation and service signaling.

### How good is FAAC?

In our benchmark, FAAC matches or beats FDK-AAC, Apple, FFmpeg and Ittiam on objective quality at 48 kHz stereo at all but two bitrates, using AAC-LC and HE-AAC v1. Apple edges ahead at 192 and 320 kbps, by at most 0.003 MOS, a negligible gap. FAAC is also the fastest of the five. The scores are computer estimates, not listening tests, and the FAAC project ran them. See the [benchmark](/docs/aac-benchmark) for charts, numbers and method, and the [listening guide](/docs/listening) to check with your own ears.

## Opus, xHE-AAC, and other alternatives {data-icon="tower-broadcast"}

Both target low bitrates and mixed speech and music. Check whether every player can decode them and what they cost to run.

- **Opus:** choose it for voice calls, WebRTC, or a player you control. FAAC and FAAD3 don't do Opus.
  - **Against xHE-AAC:** in our tests, FAAC's xHE-AAC scored about 0.1 MOS higher at 16–48 kbps. From 64 kbps up they were within 0.04.
  - **Against HE-AAC v1 and AAC-LC:** Opus scored about 0.2 higher at 24–32 kbps, and at most 0.04 higher from 40 kbps up.
  - **Encoding speed:** libopus took 5 to 6 times as much CPU time as FAAC.
  - **How we tested:** libopus 1.5.2 in December 2026, at equal average bitrates on the 49 clips of our [benchmark](/docs/aac-benchmark), 48 kHz stereo. The [chart above](#which-aac-profile-at-which-bitrate) shows every bitrate. We did not test mono speech or low-delay modes.
  - **Listening test:** in 2011, [Hydrogenaudio listeners](https://listening-tests.hydrogenaudio.org/igorc/results.html) rated Opus above two HE-AAC encoders at 64 kbps.
- **xHE-AAC:** choose it for speech and music at very low bitrates, when you know that your players decode it.
  - **Encode:** [FAAC](/docs/faac#encode-xhe-aac) built with `encoder-usac`, exhale, or Ittiam's libxaac. Upstream FDK-AAC and Apple's AudioToolbox only decode it.
  - **Decode:** [FAAD3](/docs/faad), FDK-AAC and Apple played every xHE-AAC file in our [benchmark](/docs/aac-benchmark#who-plays-whose-files).
  - **Watch out for FFmpeg:** its own decoder (9.1) does not play FAAC's speech mode, used for mono speech at up to 32 kbps. Use AAC-LC or HE-AAC v1 for speech if your listeners' players are built on it.
  - **Patents:** a [license](#patent-status-by-aac-profile) may be needed.
  - **Radio:** some DRM broadcasts use it ([DRM specification](https://www.etsi.org/deliver/etsi_es/201900_201999/201980/04.03.00_50/es_201980v040300m.pdf)). FAAD3 does not read DRM's framing.

Objective scores are computer estimates, not listening tests.

## Library capabilities {data-icon="layer-group"}

Support can depend on the specific build. Rows where no listed implementation has support are covered in the notes below.

<p class="cmp-legend"><span class="cmp-yes">✓</span> Supported · <span class="cmp-partial">†</span> Partial, or depends on the build · <span class="cmp-no">—</span> Not supported. Apple entries assume modern macOS/iOS.</p>

### AAC encoders {#aac-encoders}

| Profile or extension | [FAAC](/docs/faac) | FFmpeg native | [FDK-AAC](https://github.com/mstorsjo/fdk-aac) | [Apple AudioToolbox](https://developer.apple.com/documentation/audiotoolbox) | [Ittiam libxaac](https://github.com/ittiam-systems/libxaac) | [exhale](https://gitlab.com/ecodis/exhale) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| AAC-LC | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> |
| HE-AAC v1 (SBR) | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> |
| HE-AAC v2 (SBR + PS) | <span class="cmp-partial" title="Requires a build with encoder-ps; off by default">†</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> |
| xHE-AAC (USAC) | <span class="cmp-partial" title="Requires a build with encoder-usac; off by default">†</span> | <span class="cmp-no">—</span> | <span class="cmp-partial" title="Only in the version inside Android (AOSP), not upstream FDK-AAC">†</span> | <span class="cmp-no">—</span> | <span class="cmp-partial" title="The project recommends it only at 64 and 96 kbps">†</span> | <span class="cmp-yes">✓</span> |
| AAC-LD | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> |
| AAC-ELD (optionally with SBR) | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> |
| DRM / DRM+ audio framing | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> |

<details>
<summary>Encoder notes</summary>

- **FAAC:** HE-AAC v2 needs a build with `encoder-ps`, and xHE-AAC one with `encoder-usac`. Both are off by default.
- **FFmpeg:** builds can also include the FDK-AAC or Apple AudioToolbox encoders ([FFmpeg encoder documentation](https://ffmpeg.org/ffmpeg-codecs.html#Audio-Encoders)).
- **FDK-AAC:** only the version inside Android encodes xHE-AAC.
- **libxaac:** Ittiam recommends its xHE-AAC encoder [only at 64 and 96 kbps](https://github.com/ittiam-systems/libxaac#readme). We tested AAC-LC, HE-AAC and xHE-AAC; the other entries come from its documentation.
- **[qaac](https://github.com/nu774/qaac):** its AAC output on Windows comes from Apple's AudioToolbox, so it follows the Apple column.
- **Omitted rows:** no listed encoder implements AAC Main, SSR or LTP. FFmpeg dropped Main and LTP in 8.0.

</details>

### AAC decoders {#aac-decoders}

| Profile or extension | [FAAD](/docs/faad) | FFmpeg native | [FDK-AAC](https://github.com/mstorsjo/fdk-aac) | [Helix](https://github.com/earlephilhower/ESP8266Audio/blob/master/src/libhelix-aac/aacdec.c) | [Apple AudioToolbox](https://developer.apple.com/documentation/audiotoolbox) | [Ittiam libxaac](https://github.com/ittiam-systems/libxaac) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| AAC-LC | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> |
| AAC Main | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> |
| AAC-LTP | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> |
| HE-AAC v1 (SBR) | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> |
| HE-AAC v2 (SBR + PS) | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> |
| AAC-LD | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> |
| AAC-ELD | <span class="cmp-no">—</span> | <span class="cmp-partial" title="Build- or configuration-dependent">†</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-yes">✓</span> |
| xHE-AAC (USAC) | <span class="cmp-yes">✓</span> | <span class="cmp-partial" title="Partial: no speech mode in FFmpeg 9.1, so some files do not play">†</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-partial" title="Partial: it played 39% of the files from exhale in our benchmark">†</span> |
| DRM / DRM+ audio transport | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> | <span class="cmp-yes">✓</span> | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> | <span class="cmp-no">—</span> |

<details>
<summary>Decoder notes</summary>

- **Omitted rows:** no listed decoder implements SSR. We have not compared the error-resilient ER-LC and ER-LTP.
- **FAAD3:** HE-AAC v2 and xHE-AAC are in the default build and can be left out. It does not decode Main, SSR, LTP, ER or DRM streams.
- **FFmpeg:** ELD support depends on the build. Its xHE-AAC decoder lacks the speech mode.
- **libxaac:** we tested AAC-LC, HE-AAC and xHE-AAC. The other entries come from its documentation and source code.
- **SBR and PS** extend the LC core to HE-AAC v1 and v2.

Profile support does not guarantee every transport, sample rate, or channel layout. Check the selected release and build. Apple rates and channel layouts depend on the requested format; see [Apple's format identifiers](https://developer.apple.com/documentation/coreaudiotypes/audio-format-identifiers).

</details>

For measured decoder quality, speed, and memory, see the [decoder results](/docs/aac-benchmark#aac-decoder-quality-and-speed).

## Software licenses {#software-licenses-and-patent-rights data-icon="scale-balanced"}

| Implementation | Software license |
| :--- | :--- |
| FAAC 2.0 and later | LGPL v2.1 or later. |
| FAAD 3.0 and later | LGPL v2.1 or later. |
| FDK-AAC | [Custom license](https://github.com/mstorsjo/fdk-aac/blob/master/NOTICE) with redistribution and source-availability conditions; it grants no patent rights. [Fedora treats it as not allowed for new packages](https://docs.fedoraproject.org/tr/legal/not-allowed-licenses/), with an exception for continued packaging of `fdk-aac-free`. |
| Opus reference implementation | [Three-clause BSD license](https://www.opus-codec.org/license/); royalty-free patent licenses also apply. |
| Helix | [RealNetworks Public Source License (RPSL)](https://github.com/earlephilhower/ESP8266Audio/blob/master/src/libhelix-aac/aacdec.c), unless separately licensed under the RealNetworks Community Source License (RCSL). |
| FFmpeg | Build-dependent: LGPL v2.1+ by default; GPL v2+ when GPL components are enabled. See [FFmpeg's licensing guidance](https://www.ffmpeg.org/legal.html). |
| [qaac](https://github.com/nu774/qaac) | AAC output needs Apple's proprietary CoreAudioToolbox libraries, which you supply from an Apple installer; check Apple's terms. Its ALAC encoder is cross-platform. |
| exhale | [BSD-style license](https://gitlab.com/ecodis/exhale/-/blob/master/include/License.htm); it grants no patent rights. |
| libxaac | [Apache 2.0](https://github.com/ittiam-systems/libxaac/blob/main/LICENSE). |
| Legacy FAAD2 | GPL v2 or later. |
| [FAAD2 compatibility shim](https://github.com/FreewareAdvancedAudio/faad2) | GPL v2 or later; implements the `NeAACDec*` API over FAAD3. |
| Legacy FAAC 1.x | Included ISO MPEG-4 reference code under terms distinct from the LGPL; check the exact release. |

Check the license shipped with the exact version you use.

## Patent status by AAC profile {#patent-status-by-aac-profile data-icon="gavel"}

| Format or profile | Patent status |
| :--- | :--- |
| AAC-LC | Expired |
| HE-AAC v1 | Expired, including Spectral Band Replication (SBR) |
| HE-AAC v2 | Parametric Stereo expires in **2030** |
| xHE-AAC, with MPEG-D DRC (uniDRC) | Expires by **2036** (our estimate) |
| MP3 | Expired; [licensing ended in 2017](https://www.engadget.com/2017/05/12/mp3-is-dead-long-live-aac/) |
| Opus | [Royalty-free licenses](https://www.opus-codec.org/license/) |
| FLAC | [Royalty-free](https://xiph.org/flac/) |
| ALAC | [Apache 2.0 source](https://macosforge.github.io/alac/), which includes a patent license |

- **Licensing:** products that encode or decode HE-AAC v2 or xHE-AAC may need a license from the [Via LA AAC program](https://www.via-la.com/licensing-programs/aac/), whichever library they use. It covers both at one price.
- **The 2036 estimate** covers the features in FAAC and FAAD3. It comes from US filing dates in Via LA's [patent list](https://www.via-la.com/licensing-programs/aac/#patent-list), where some patents on other features run longer.
- **This is not legal advice.** Patents differ by country and implementation.
