---
title: "FAAC 3.1 is released"
date: 2026-12-17
description: "FAAC 3.1 release notes: named input speaker layouts with faac --channels, correlated noise for high-frequency stereo, a faster faam and libfaam fixes."
---

# FAAC 3.1 is released

[FAAC 3.1](https://github.com/FreewareAdvancedAudio/faac/releases/tag/faac-3.1) is out, with Windows builds of the tools and libraries attached to the release.

Upgrade if any of these apply to you:

- You encode quad, 6.0, 6.1, 7.0 or hexagonal audio: 3.0 moved, dropped or refused some of those speakers.
- You use `faam`, especially on Windows or in a pipe: it is much faster.
- You handle MP4 files from other people: several hangs, leaks and track-loss bugs are fixed.

## Before you upgrade

- **`faac -I` is removed.** Use `--channels` instead: `-I 1,6` on a 5.1 file in AAC order is now `--channels FC,FL,FR,BL,BR,LFE`.
- **libfaac's ABI is 3.1.0 and its SONAME is still 3.** Programs that use the new `FAAC_LAYOUT_WAV_*` values need libfaac 3.1 at run time.

## Speaker layouts

Quad, hexagonal, 6.0, 6.1 back, 6.1 and 7.0 input now keep each speaker in place, coded with a program config element as 7.1 already is. Before, quad played its rear pair from the centre, 6.0 and hexagonal lost a channel to the LFE low-pass, and seven channels were refused. 6.1 is coded as 6.1 back.

`faac` picks the layout from the WAVE channel mask, or you can name it with `--channels`, as a layout or as a list in file order:

```sh
# A quad WAV file
faac --channels quad -o out.m4a quad.wav

# A 5.1 file whose channels are in AAC order (formerly -I 1,6)
faac --channels FC,FL,FR,BL,BR,LFE -b 384 -o out.m4a movie51.wav
```

The layout names are `mono`, `stereo`, `3.0`, `4.0`, `quad`, `5.0`, `5.1`, `hexagonal`, `6.0`, `6.1-back`, `6.1`, `7.0` and `7.1`. The layout change leaves the output for mono, stereo and the layouts `faac` already handled as it was.

Player support varies. In our screening on one Mac:

- FDK could not downmix quad, hexagonal, 6.0 or 7.0 to stereo.
- Apple's decoder lost channels from HE-AAC: the back centre on hexagonal and 6.0, and the back pair on 7.0.
- libxaac stops at six channels.

We have not tested Android or iOS devices.

## High-frequency stereo

When left and right are in phase in a noise-filled band, `faac` now marks the band as correlated noise, so both channels can share one noise signal. Streams were the same size on every clip in our benchmark.

- FAAD3, FDK and libxaac act on the mark.
- FFmpeg and Apple's AudioToolbox ignore it and decode as before, and so do players built on them.
- It is absent from HE-AAC v1 at 32 kbps and below, VBR `-q 1` and HE-AAC v2.

Our objective scores cannot see how the two channels relate, and we have no listening tests of this change.

## Faster faam

`faam` now does far fewer seeks and writes, and no longer uses a temporary file for each fragment streamed to stdout. Output files are unchanged. Median times for a 60 MB AAC stream on Linux (GCC 14.2, glibc):

| Command | Before | After |
| :--- | ---: | ---: |
| demux | 120 ms | 45 ms |
| demux, fragmented | 140 ms | 70 ms |
| mux to stdout | 610 ms | 90 ms |

Windows gains more, mostly from a cheaper progress clock: on one machine, demux of a 62 MB stream went from 2.5 s to 0.11 s.

## Fixes

- A file with eight or more tracks plus chapters no longer loses an audio track.
- A file where two tracks share an ID no longer sends `faad` or `faam demux` into an endless loop.
- `faam tag` and `faam chapter` now refuse a file whose `moov` is cut short, instead of damaging it.
- `faad` no longer leaks memory on a file with several AAC tracks of ID 0.
- Builds from a source tarball no longer print the version twice.

## Get it

- **Windows:** [MSVC build](https://github.com/FreewareAdvancedAudio/faac/releases/download/faac-3.1/faac-3.1-MSVC.zip) or [MSYS2 UCRT64 build](https://github.com/FreewareAdvancedAudio/faac/releases/download/faac-3.1/faac-3.1-MSYS2-UCRT64.zip).
- **Source:** [faac-3.1.tar.gz](https://github.com/FreewareAdvancedAudio/faac/archive/refs/tags/faac-3.1.tar.gz), then follow the [build steps](/docs/install#build-the-current-libraries-and-tools-from-source).
- **Package managers** may still ship an older version; check with `faac -h`.

The FAAD2 compatibility library has no new release. The full list of changes is in the [changelog](/docs/changes). Please report problems in the [issue tracker](https://github.com/FreewareAdvancedAudio/faac/issues).
