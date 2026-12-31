---
title: "FAAC 3.2: Open-Source xHE-AAC Encoder and Decoder"
date: 2026-12-31
description: "FAAC 3.2 adds an open-source xHE-AAC (USAC) encoder and decoder in LGPL C, better HE-AAC decoding, 5.1.2, and an encoder that needs far less memory."
ogImage: og-faac-3.2.jpg
ogImageAlt: "FAAC 3.2: open-source xHE-AAC encoder and decoder"
---

# FAAC 3.2: open-source xHE-AAC encoder and decoder

Six weeks ago, FAAC 3.0 shipped with a brand-new decoder. We're closing 2026 with the newest AAC profile, in both directions: FAAC 3.2 encodes and decodes xHE-AAC (also called USAC), the best AAC profile at low bitrates. It also fixes two security issues and HE-AAC playback, and cuts the encoder's memory use by up to half.

Upgrade if any of these apply to you:

- **You open MP4 files from other people:** 3.2 fixes two [security advisories](#security-fixes) that affect 3.0 to 3.1.2.
- You send speech or music at 16 to 48 kbps: xHE-AAC sounds better there than HE-AAC.
- You play HE-AAC, especially radio: several streams sounded wrong, and damaged frames recover badly in 3.1.
- You use `faac --drc`: 3.1 could make loud music far too loud.
- You edit tags or chapters with `faam`: in some MP4 files (those whose `mdat` has size 0), 3.1 overwrote the audio.
- You run on a microcontroller: the encoder needs less heap and under 3 KiB of stack.

## Before you upgrade

- **`faac --drc` from a pipe needs `--drc-ref-level`.** It now measures the loudness of a file, which it cannot do on a pipe. Give the real level; players turn the volume up or down by it.
- **xHE-AAC encoding is off by default, because the format is still [patented](#patents).** Build with `-Dencoder-usac=true` to turn it on; the Windows downloads do not have it. Decoding is on by default.
- **libfaad is larger**, because it decodes xHE-AAC: about 341 KB instead of 150 KB on Linux arm64. `-Ddecoder-usac=false` leaves it out.
- **`faad --adts` refuses 5.1.2 and 6.1**, which ADTS cannot carry. It used to label them as 5.1 and 3.0.

## Security fixes

Both issues affect 3.0 to 3.1.2 and need a crafted MP4 file. Update if you handle files that you did not make.

- **Memory and CPU time in libfaam** ([GHSA-vr3r-hp3p-9h2p](https://github.com/FreewareAdvancedAudio/faac/security/advisories/GHSA-vr3r-hp3p-9h2p)): a file of about 1 KB could take 1.6 GB of memory, and one of 2 MB kept `faad` busy for many seconds. Programs that open MP4 files with libfaam are affected, too.
- **Reading past a video sample in `faam demux`** ([GHSA-w2g2-vqh8-7c9r](https://github.com/FreewareAdvancedAudio/faac/security/advisories/GHSA-w2g2-vqh8-7c9r)): a crafted video track could make it read out of bounds, or write until the disk is full. The libraries are not affected.

Thanks to [norvad0000](https://github.com/norvad0000), who found, reported and fixed both.

## xHE-AAC

```sh
meson setup build -Dencoder-usac=true
meson compile -C build
./build/frontend/faac --profile xhe-aac -b 24 -o out.m4a in.wav
./build/frontend/faad -o out.wav out.m4a
```

Average objective score (MOS, 1 to 5) for 48 kHz stereo:

| Bitrate | FAAC default build | xHE-AAC | Gain |
| ---: | ---: | ---: | ---: |
| 16 kbps | 2.914 | 3.321 | +0.41 |
| 24 kbps | 3.475 | 3.821 | +0.35 |
| 32 kbps | 3.846 | 4.163 | +0.32 |
| 64 kbps | 4.574 | 4.647 | +0.07 |
| 128 kbps | 4.868 | 4.884 | +0.02 |

- **Mono speech** at 20 to 32 kbps gains 0.14 to 0.29 over AAC-LC. xHE-AAC has a speech mode for it, which FAAC picks frame by frame.
- **Higher bitrates:** the stereo image stays closer to the original, but the overall gain is small. From 128 kbps up we suggest AAC-LC, which plays anywhere.
- **Speed:** 647× real time on an M1 Pro, against 53× for the encoder in Android and 23× for exhale. It also runs [in real time on an ESP32](/docs/esp32-aac#xhe-aac).

These are computer estimates from our own [benchmark](/docs/aac-benchmark#xhe-aac-quality), not listening tests.

### Will it play?

- **Yes** in `faad`, Apple's decoder and FDK-AAC, which played every file in our test.
- **Not always in FFmpeg.** Version 9.1 does not decode the speech mode, which FAAC uses for mono speech at up to 32 kbps. Use AAC-LC or HE-AAC v1 for speech if your listeners' players rely on it.
- **Not in `.aac` files.** xHE-AAC needs MP4 or raw frames.

### Other open encoders

| Encoder | Also decodes | How it compares |
| :--- | :---: | :--- |
| FAAC 3.2 | Yes | LGPL; fastest, exact bitrates |
| [exhale](https://gitlab.com/ecodis/exhale) | No | Better on mono speech; presets instead of exact bitrates |
| [libxaac](https://github.com/ittiam-systems/libxaac) | Yes | Apache 2.0; 24× real time; its README limits xHE-AAC encoding to 64 and 96 kbps |
| FDK in Android | Yes | Custom license; less pre-echo on sharp attacks, lower average scores |

### Patents

xHE-AAC is patented, and the LGPL does not cover patents. Products may need a [Via LA license](/docs/comparison#patent-status-by-aac-profile) until the patents expire, by 2036. AAC-LC and HE-AAC v1 patents have expired.

## Loudness and night mode

- `faac --drc music` (or `speech`, `film`) stores how loud a file is, and gains that let players even it out. It now works for xHE-AAC, too.
- `faad --drc-effect night` applies them. Other choices include `noisy`, `limited` for small speakers, and `dialog`.
- Android sets the volume by this data, and can play such files much quieter on headphones.

## Surround

- `faac` and `faad` handle **5.1.2**, with two top front speakers, in MP4.
- A stereo or mono build of libfaad plays 5.1 and 7.1 mixed down with `--downmix`, where it refused them.
- Surround sounds better at the same bitrate.

## Better HE-AAC

- **Decoding:** the high band is no longer 1 to 3 dB too loud in streams that use smoothing, HE-AAC v2 keeps the right phase, and treble no longer bursts out after a lost frame.
- **Mono radio from a pipe** starts about 2 seconds sooner in `faad`.
- **Encoding:** attacks blur less above the crossover.

## Less memory

Heap for a 48 kHz stereo encoder:

| | 3.1.2 | 3.2 |
| :--- | ---: | ---: |
| AAC-LC | 90 KiB | 66 KiB |
| HE-AAC v1 | 141 KiB | 80 KiB |
| HE-AAC v2 (`encoder-ps`) | 183 KiB | 82 KiB |

On an ESP32, that changes what fits without PSRAM:

- A classic ESP32 now encodes HE-AAC v2, at 2.2 times real time or better.
- An ESP32-S3 now encodes 5.1 AAC-LC in 179 KB, at 2.1 times real time.

`-Dconst-tables=true` also moves lookup tables from RAM to flash. See [AAC on ESP32](/docs/esp32-aac#trim-the-build).

## Get it

- **Windows:** builds are on the [releases page](https://github.com/FreewareAdvancedAudio/faac/releases).
- **Source:** follow the [build steps](/docs/install#build-the-current-libraries-and-tools-from-source).
- **Package managers** may still ship an older version; check with `faac -h`.

The full list of changes is in the [changelog](/docs/changes). Please report problems in the [issue tracker](https://github.com/FreewareAdvancedAudio/faac/issues).

## Next up: 2027

This is just the first drop. In 2027 we plan to make xHE-AAC sound better, run faster and fit in less memory. Work on cleaner attacks and smarter use of bits, for AAC-LC and HE-AAC too, is already under way. Happy New Year!
