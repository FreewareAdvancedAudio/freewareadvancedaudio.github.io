---
title: "Install FAAC and FAAD: Packages and Source"
description: "Install the FAAC encoder and FAAD decoder from packages or build FAAD3 from source. Check whether you got GPL FAAD2 or LGPL FAAD3."
---

# Installation Guide

One source tree builds everything: the FAAC encoder, FAAD decoder, FAAM MP4 muxer and FAAR resampler, as libraries and command-line tools. FAAC 3.2 is the latest release.

Many package managers still ship older versions, so [check which one you got](#which-version-did-i-get).

## Windows {data-icon="windows"}

Download a build from the [releases page](https://github.com/FreewareAdvancedAudio/faac/releases).

## macOS (Homebrew) {data-icon="apple"}

```bash
brew install faac
```

This installs all four libraries and tools. `brew install faad2` is only for programs that still need the old FAAD2 API.

## Linux Package Managers {data-icon="linux"}

### Debian / Ubuntu
```bash
sudo apt update
sudo apt install faac faad
```

### Fedora / RHEL
```bash
sudo dnf install faac faad2
```

### Arch Linux
```bash
sudo pacman -S faac faad2
```

## Which version did I get? {data-icon="scale-balanced"}

The encoder prints its version with `faac -h`. For the decoder, the license and API depend on what your package manager ships:

| Decoder | License | API | How to tell |
| :--- | :--- | :--- | :--- |
| **FAAD3** (current) | LGPL v2.1+ | `faad_*` in `faad3.h` | `pkg-config --modversion faad3` prints a version |
| **FAAD2** (no longer supported) | GPL v2+ | `NeAACDec*` in `neaacdec.h` or `faad.h` | `pkg-config --modversion faad2` prints a version |
| **FAAD2 compatibility shim** (runs on FAAD3) | GPL v2+ | Same as FAAD2 | As FAAD2, but `pkg-config --list-all` describes it as "FAAD2 compatibility shim over libfaad3" |

- **Linking from closed-source code:** use FAAC 2.0 or later, and FAAD3. See [software licenses](/docs/comparison#software-licenses-and-patent-rights).
- **Moving off FAAD2:** see the [migration guide](/docs/faad#moving-from-faad2).

## Build the current libraries and tools from source {data-icon="code"}

### Building the libraries and tools (Meson / Ninja)

```bash
git clone https://github.com/FreewareAdvancedAudio/faac.git
cd faac

meson setup build
meson compile -C build
sudo meson install -C build
```

The defaults decode every supported profile, but encode only AAC-LC and HE-AAC v1. Add options to the `meson setup` line to change that:

| Option | Effect |
| :--- | :--- |
| `-Dencoder-usac=true` | Adds [xHE-AAC encoding](/docs/faac#encode-xhe-aac) |
| `-Dencoder-ps=true` | Adds HE-AAC v2 encoding |
| `-Dencoder=false` or `-Ddecoder=false` | Leaves out the encoder or the decoder |
| `-Dfrontend=false` | Leaves out the command-line tools |

- **ESP32 and other microcontrollers:** [build for ESP-IDF](/docs/esp32-aac#start-building), without Meson.
- **Your own CMake project:** see [building libfaac with CMake](/docs/libfaac#building-with-cmake).

**Next:** the [`faac`](/docs/faac-cli) and [`faad`](/docs/faad-cli) manuals, or the C APIs for [encoding](/docs/libfaac) and [decoding](/docs/libfaad).
