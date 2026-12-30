---
layout: home
title: "FAAC & FAAD: Dependency-Free AAC Encoder and Decoder in C"
titleTemplate: false
description: "FAAC and FAAD encode and decode AAC-LC, HE-AAC and xHE-AAC in dependency-free LGPL C. Faster than FDK-AAC in published tests, and real time on ESP32."
hero:
  name: "Freeware Advanced Audio"
  text: "Fast, compact AAC encoding and decoding in C"
  tagline: "FAAC encodes and FAAD decodes AAC-LC, HE-AAC and xHE-AAC, from microcontrollers to desktops."
  image:
    alt: "Freeware Advanced Audio visualizer"
  actions:
    - theme: brand
      text: "Get Started"
      link: "/docs/install"
    - theme: alt
      text: "Try Your Own Music"
      link: "/playground"
    - theme: alt
      text: "Choose an Implementation"
      link: "/docs/comparison"
features:
  - icon: "<i class=\"fa-solid fa-bolt feature-icon feature-icon--cyan\" aria-hidden=\"true\"></i>"
    title: "Fast encoding"
    details: "Faster than every compared encoder in every AAC profile in published testing, and real time on the ESP32 and ESP32-S3."
    link: "/docs/aac-benchmark"
    linkText: "Compare encoding speed"
  - icon: "<i class=\"fa-solid fa-sliders feature-icon feature-icon--blue\" aria-hidden=\"true\"></i>"
    title: "Build only what you need"
    details: "Switch off HE-AAC, xHE-AAC, DAB, DRC, or channels at build time; on ESP32 the decoder builds from 30 KB of flash."
    link: "/docs/esp32-aac#trim-the-build"
    linkText: "See build options"
  - icon: "<i class=\"fa-solid fa-headphones feature-icon feature-icon--violet\" aria-hidden=\"true\"></i>"
    title: "Competitive audio quality"
    details: "Leading aggregate objective quality scores in published testing. Fine-tuned across speech, music, and difficult passages."
    link: "/docs/aac-benchmark"
    linkText: "See quality results"
  - icon: "<i class=\"fa-solid fa-code feature-icon feature-icon--cyan\" aria-hidden=\"true\"></i>"
    title: "Open development"
    details: "One C codebase from microcontrollers to desktops, with CLI guides and C APIs. Check the license and release status of the library you plan to use."
    link: "/docs/install"
    linkText: "Choose your library"
---

<div class="home-technical-wrapper vp-doc">

## More audio. Less overhead. {data-icon="gauge-high"}

### Fast encoding and decoding

<BenchmarkShowcase view="speed" />

The lead is wider in HE-AAC v1, where FAAC encodes 7.7× as fast as FDK-AAC. FAAD3 also played every test file correctly. We ran these tests ourselves, on a FAAC 3.2 pre-release and a MacBook Pro (M1 Pro) in December 2026: see the [benchmark results and tested versions](/docs/aac-benchmark).

### Build only what you need {data-icon="sliders"}

HE-AAC, xHE-AAC, DAB frames, dynamic range control and channel count are all [build options](/docs/esp32-aac#trim-the-build). With every AAC profile built in, FAAC and FAAD3 together are still about a third smaller than FDK-AAC ([whole-library comparison](/docs/aac-benchmark#aac-library-size-faac-and-faad3-vs-fdk-aac)).

<Esp32Showcase view="build" />

## AAC-LC, HE-AAC and xHE-AAC. Faster than real time. On an ESP32. {data-icon="microchip"}

The same libraries stream music, record audio and send speech at 16 kbps on an ESP32-S3 or an original ESP32, without PSRAM.

<Esp32Showcase view="home" />

[Pick a board, profile and build for AAC on ESP32](/docs/esp32-aac).

## Hear FAAC with your own music {data-icon="headphones"}

[Drop your own music into the converter](/playground), choose a bitrate, and listen. It runs in your browser: nothing to install, nothing uploaded. For a closer comparison, the [listening guide](/docs/listening) walks through a controlled test.

## Choose your starting point {data-icon="compass"}

| What you want to do | Start here |
| :--- | :--- |
| Encode music, speech, or streaming audio | [Install FAAC](/docs/install), then try the [CLI and C API](/docs/faac) |
| Play or decode existing AAC files | [FAAD decoder guide](/docs/faad) and [libfaad API reference](/docs/libfaad) |
| Mux, demux, or tag MP4/M4A files | [FAAM guide](/docs/faam), [libfaam C API](/docs/libfaam), and [faam(1)](/docs/faam-cli) |
| Convert audio sample rates | [FAAR guide](/docs/faar), [libfaar C API](/docs/libfaar), and [faar(1)](/docs/faar-cli) |
| Get the best sound at 16–48 kbps | [Encode xHE-AAC](/docs/faac#encode-xhe-aac), and check which [players support it](/docs/comparison#opus-xhe-aac-and-other-alternatives) |
| Choose an encoder or decoder for your application | [Implementation selection guide](/docs/comparison), including hardware, profiles, and licensing |
| Run AAC encoding or decoding on a microcontroller | [AAC on ESP32](/docs/esp32-aac) |

## Where FAAC and FAAD are used {data-icon="layer-group"}

From camera firmware to desktop audio tools, these projects integrate FAAC or FAAD:

| Project | Integration |
| :--- | :--- |
| [Thingino](https://thingino.com/) | [Packages FAAC](https://github.com/themactep/thingino-firmware/blob/stable/package/faac/faac.mk) for open-source firmware for Ingenic IP cameras. |
| [GStreamer](https://gstreamer.freedesktop.org/) | Provides [FAAC encoding](https://gstreamer.freedesktop.org/documentation/faac/index.html) and [FAAD2 decoding](https://gstreamer.freedesktop.org/documentation/faad/index.html) elements for multimedia pipelines. |
| [LightNVR](https://lightnvr.com/) | Bundles the [FAAC encoder](https://github.com/opensensor/lightNVR/blob/main/src/video/faac_encoder.c) to transcode camera audio to AAC in its open-source network video recorder. |
| [VLC Media Player](https://www.videolan.org/vlc/) | Includes a [FAAD2 decoder integration](https://github.com/videolan/vlc/blob/master/modules/codec/faad.c). |
| [Audacious](https://audacious-media-player.org/) | Uses a [FAAD2 decoder plugin](https://github.com/audacious-media-player/audacious-plugins/blob/4.1.x/src/aac/aac.cc) to play AAC files in its audio player. |
| [fre:ac](https://www.freac.org/) | [Uses FAAC and FAAD2](https://github.com/enzo1982/freac/blob/master/Readme) for AAC conversion in its audio converter and CD ripper. |
| [AudioBook Boss](https://audiobookboss.app/) | Uses FAAC and FAAD3 to encode and decode AAC audio in its desktop audiobook manager. |

Available libraries and features depend on each project's version and build. Report reproducible library problems in [FAAC and FAAD issues](https://github.com/FreewareAdvancedAudio/faac/issues), including your library version and settings.

## Latest from the blog {data-icon="newspaper"}

<BlogList :limit="3" />

[All posts](/blog/)

## Quick questions {data-icon="circle-question"}

### How do I install the libraries and tools?

Use a package manager or build from source. The [installation guide](/docs/install) explains the options and why package versions matter.

### Which software license do FAAC and FAAD use?

The FAAC encoder, FAAD3, FAAM and FAAR are LGPL v2.1+. Legacy FAAD2, which many package managers still ship as `faad2`, is GPL v2+. [Which version did I get?](/docs/install#which-version-did-i-get) Moving off FAAD2? See the [migration guide](/docs/faad#moving-from-faad2).

### Do AAC patents affect my use?

Patent considerations depend on the AAC profile and jurisdiction. See [patent status by profile](/docs/comparison#patent-status-by-aac-profile).

### How can I help improve quality?

Share the exact encoder version, settings, source sample you have permission to distribute, and what you hear. Our [listening guide](/docs/listening) explains how to make a useful comparison and report.

</div>
