---
title: "AAC on ESP32: Encoder and Decoder Guide"
description: "Run FAAC encoding and FAAD decoding in real time on ESP32 and ESP32-S3: ESP-IDF setup, AAC-LC, HE-AAC, xHE-AAC and 5.1 speeds, RAM needs and build sizes."
pageClass: esp32-aac-page
---

# AAC on ESP32

The ESP32-S3 and the classic ESP32 encode and decode AAC-LC, HE-AAC and xHE-AAC in real time, without PSRAM. This page helps you pick a board, build the libraries with ESP-IDF, and check that they fit next to your app.

## Choose your board

| You are building | Board | Profile | Watch out for |
| :--- | :--- | :--- | :--- |
| Wi-Fi speaker, internet radio | S3 or classic ESP32 | Decode AAC-LC and HE-AAC | HE-AAC v2 takes 112 KB of heap |
| Voice assistant, intercom, baby monitor | S3 or classic ESP32 | AAC-LC voice, or [xHE-AAC](#xhe-aac) at 16–24 kbps | |
| Voice recorder, dashcam | S3 or classic ESP32 | Encode AAC-LC or HE-AAC v1 | |
| Voice prompts on a panel or appliance | Any, the C6 included | Decode mono AAC-LC | On the C6, keep prompts mono at 16 or 24 kHz |
| Surround recording or playback | ESP32-S3 | 5.1 AAC-LC | Encoding takes 179 KB of heap |

Speed for 48 kHz stereo music, in times real time. 5× means about 20% of one core:

| Board | | AAC-LC | HE-AAC v1 | HE-AAC v2 | xHE-AAC |
| :--- | :--- | ---: | ---: | ---: | ---: |
| **ESP32-S3** (240 MHz) | Decode | 12.2× | 5.1× | 5.3× | 4.6× |
| | Encode | 5.0× | 5.2× | 2.8–3.4× | 4.0× |
| **Classic ESP32** (240 MHz) | Decode | 10.8× | 4.7× | 4.8× | 4.1× |
| | Encode | 4.0× | 3.9× | 2.2–2.5× | 3.2× |
| **ESP32-C6** (160 MHz, no FPU) | Decode | 0.8× | 0.2× | 0.2× | 0.2× |
| | Encode | 0.4× | 0.2× | – | – |

**The ESP32-C6 has no FPU**, so use FAAC and FAAD3 there for mono AAC-LC voice only: 4.1× to decode and 1.6× to encode at 24 kHz. For music, decode with [Helix](https://github.com/earlephilhower/ESP8266Audio): 8.0× for AAC-LC and 2.2× for HE-AAC v1.

## Start building

Tested with ESP-IDF 5.5 on an ESP32-S3 and a classic ESP32. You do not need Meson. ESP-IDF compiles FAAC from source.

**1. Add the source** to your project folder, at the 3.2 release:

```sh
git submodule add https://github.com/FreewareAdvancedAudio/faac.git faac
git -C faac checkout faac-3.2
git add faac
```

**2. Add a component** for each library you need.

`components/libfaad/CMakeLists.txt`, the decoder:

```cmake
set(FAAC "${CMAKE_CURRENT_LIST_DIR}/../../faac")
file(GLOB SRCS "${FAAC}/libfaad/*.c" "${FAAC}/common/*.c")

idf_component_register(SRCS ${SRCS}
    INCLUDE_DIRS "${FAAC}/include"
    PRIV_INCLUDE_DIRS "${FAAC}/common")

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    COMMON_PREFIX=faad_ PACKAGE="faac" PACKAGE_VERSION="3.2"
    MAX_CHANNELS=2)
target_compile_options(${COMPONENT_LIB} PRIVATE -O2)
```

`components/libfaac/CMakeLists.txt`, the encoder:

```cmake
set(FAAC "${CMAKE_CURRENT_LIST_DIR}/../../faac")
file(GLOB SRCS "${FAAC}/libfaac/*.c" "${FAAC}/common/*.c")
list(FILTER SRCS EXCLUDE REGEX "quantize_sse")

idf_component_register(SRCS ${SRCS}
    INCLUDE_DIRS "${FAAC}/include"
    PRIV_INCLUDE_DIRS "${FAAC}/common")

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    COMMON_PREFIX=faac_ PACKAGE="faac" PACKAGE_VERSION="3.2"
    MAX_CHANNELS=2)
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -Wno-enum-compare)
```

Then add `libfaad` or `libfaac` to `PRIV_REQUIRES` in `main/CMakeLists.txt`.

**3. Run the chip at full speed.** ESP-IDF starts at 160 MHz with small caches. On an S3, these lines in `sdkconfig.defaults` made the codecs about 1.7 times as fast:

```ini
CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=y
CONFIG_ESPTOOLPY_FLASHMODE_QIO=y
CONFIG_ESP32S3_INSTRUCTION_CACHE_32KB=y
CONFIG_ESP32S3_DATA_CACHE_64KB=y
```

A classic ESP32 needs only the first two. Check that your board supports QIO flash.

**4. Give the task enough stack.** Too little corrupts memory:

| Task | Stack |
| :--- | ---: |
| Decode HE-AAC or xHE-AAC | 12 KB |
| Decode AAC-LC, or encode any profile | 4 KB, plus what your own code needs |

**5. Call the API** to [decode](/docs/libfaad) or [encode](/docs/libfaac).

<details>
<summary>Complete test program: encodes two seconds of a tone, decodes it and prints the speed</summary>

`main/CMakeLists.txt`:

```cmake
idf_component_register(SRCS "main.c" PRIV_REQUIRES libfaac libfaad esp_timer)
```

`main/main.c`:

```c
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "faac.h"
#include "faad3.h"

#define RATE 48000

static void aac_task(void *arg)
{
    faac_params p;
    faac_params_init(&p, sizeof p);
    p.sample_rate = RATE;
    p.channels = 2;
    p.bit_rate = 128000;
    p.object_type = FAAC_OBJ_LC;
    p.stream_format = FAAC_STREAM_ADTS;
    p.input_format = FAAC_INPUT_16BIT;
    faac_encoder *enc = NULL;
    faac_status es = faac_encoder_open(&p, &enc);

    faad_config c;
    faad_config_init(&c, sizeof c);
    c.stream_format = FAAD_STREAM_ADTS;
    c.output_format = FAAD_OUTPUT_16BIT;
    faad_decoder *dec = NULL;
    faad_status ds = faad_decoder_open(&c, NULL, 0, &dec);
    if (es != FAAC_OK || ds != FAAD_OK) {
        printf("open failed: %s, %s\n", faac_strerror(es), faad_strerror(ds));
        vTaskDelete(NULL);
    }

    faac_encoder_info ei = { .struct_size = sizeof ei };
    faac_encoder_get_info(enc, &ei);
    faad_stream_info di = { .struct_size = sizeof di };
    faad_decoder_get_info(dec, &di);
    int16_t *in = malloc(ei.frame_samples * 2 * sizeof *in);
    uint8_t *aac = malloc(ei.max_output_bytes);
    int16_t *out = malloc(di.max_output_bytes);

    int64_t enc_us = 0, dec_us = 0;
    uint32_t bytes = 0, played = 0, t = 0;
    while (t < 2 * RATE) {
        for (uint32_t i = 0; i < ei.frame_samples; i++, t++)
            in[2 * i] = in[2 * i + 1] = 8000 * sinf(2 * (float)M_PI * 440 * t / RATE);

        uint32_t n = 0, used = 0, pcm = 0, flags = 0;
        int64_t t0 = esp_timer_get_time();
        faac_encoder_encode(enc, in, ei.frame_samples * 2, aac, ei.max_output_bytes, &n);
        int64_t t1 = esp_timer_get_time();
        if (n)
            faad_decode_frame(dec, aac, n, &used, out, di.max_output_bytes, &pcm, &flags);
        dec_us += esp_timer_get_time() - t1;
        enc_us += t1 - t0;
        bytes += n;
        played += pcm;
        vTaskDelay(1);
    }
    printf("%u bytes of AAC, %u bytes of PCM\n", (unsigned)bytes, (unsigned)played);
    printf("encode %.1fx, decode %.1fx real time, %u bytes of stack left\n",
           1e6 * t / RATE / enc_us, 1e6 * t / RATE / dec_us,
           (unsigned)uxTaskGetStackHighWaterMark(NULL));
    faac_encoder_close(&enc);
    faad_decoder_close(&dec);
    vTaskDelete(NULL);
}

void app_main(void)
{
    xTaskCreate(aac_task, "aac", 16 * 1024, NULL, 5, NULL);
}
```

</details>

## What each feature costs in RAM

<Esp32Budget />

Peak heap for one codec, built with `MAX_CHANNELS=2`. Only xHE-AAC varies with the bitrate.

| Profile | Decode mono | Decode stereo | Encode mono | Encode stereo |
| :--- | ---: | ---: | ---: | ---: |
| AAC-LC | 41 KB | 41 KB | 38 KB | 66 KB |
| HE-AAC v1 | 90 KB | 90 KB | 45 KB | 82 KB |
| HE-AAC v2 | – | 112 KB | – | 85 KB |
| xHE-AAC | 75–86 KB | 98–109 KB | 40–49 KB | 68–86 KB |
| xHE-AAC speech mode | 52–57 KB | – | 58–76 KB | – |
| 5.1 AAC-LC (S3) | – | 145 KB | – | 179 KB |

The 5.1 figures are for all six channels, with `MAX_CHANNELS=6`. Add the task stack, the lookup tables ([static RAM](#trim-the-build)) and your own buffers.

## If it doesn't fit

Check `heap_caps_get_free_size(MALLOC_CAP_INTERNAL)` once Wi-Fi, Bluetooth and your tasks are running. Then work down this list:

1. **Move the tables to flash** with [`const-tables`](#tables-in-flash). It frees up to 58 KB for the decoder and 19 KB for the encoder.
2. **Use AAC-LC, or encode mono.** AAC-LC decodes in less than half the heap of HE-AAC.
3. **Leave out profiles** you do not need ([below](#trim-the-build)).
4. **Use PSRAM.**

### When you need PSRAM

Only when your app leaves too little internal RAM: every profile above ran without it. Your module needs to have PSRAM, which depends on the board and not the chip.

Define `AllocMemory` and `FreeMemory` at build time to place the codec there. On an S3, that moves nearly all of the decoder's heap. AAC-LC decodes as fast as before, and HE-AAC and xHE-AAC take about 15% longer.

## Trim the build

The defaults decode every profile, but encode only AAC-LC and HE-AAC v1. With ESP-IDF, add the macros to `target_compile_definitions`. With Meson, use the option.

### Playing AAC (FAAD)

Each row also leaves out everything in the rows above it:

| Leave out | Macros | Meson | Flash | Static RAM |
| :--- | :--- | :--- | ---: | ---: |
| Nothing | | | 172 KB | 58 KB |
| xHE-AAC | `FAAD_DISABLE_USAC` `FAAD_DISABLE_UNIDRC` | `-Ddecoder-usac=false` | 79 KB | 58 KB |
| DAB+ radio, and loudness control | `FAAD_DISABLE_DAB` `FAAD_DISABLE_DRC` | `-Ddecoder-dab=false -Ddecoder-drc=false` | 72 KB | 46 KB |
| HE-AAC v2, which then plays as mono | `FAAD_DISABLE_PS` | `-Ddecoder-ps=false` | 60 KB | 36 KB |
| HE-AAC, which then plays without treble | `FAAD_DISABLE_SBR` | `-Ddecoder-sbr=false` | 30 KB | 32 KB |

### Recording AAC (FAAC)

| I need to record | Macros | Meson | Flash | Static RAM |
| :--- | :--- | :--- | ---: | ---: |
| AAC-LC | `FAAC_ENCODER_SBR=0` | `-Dencoder-sbr=false` | 37 KB | 20 KB |
| AAC-LC and HE-AAC v1 | | Defaults | 47 KB | 20 KB |
| HE-AAC v2 as well | `FAAC_ENCODER_PS=1` | `-Dencoder-ps=true` | 57 KB | 20 KB |
| xHE-AAC as well as v1 | `FAAC_ENCODER_USAC=1` `FAAC_ENCODER_UNIDRC=1` | `-Dencoder-usac=true` | 117 KB | 23 KB |

For 5.1, set `MAX_CHANNELS=6` (`-Dmax-channels=6`). It adds about 1 KB of flash.

### Tables in flash

`FAAC_CONST_TABLES` (`-Dconst-tables=true`) works for both libraries. It keeps the lookup tables in flash instead of computing them into RAM:

| ESP32-S3 build | Static RAM | Flash |
| :--- | ---: | ---: |
| AAC-LC decoder | 32 → 0.7 KB | 30 → 57 KB |
| Default decoder | 58 → 0.7 KB | 172 → 235 KB |
| Default encoder | 20 → 1.3 KB | 47 → 64 KB |
| Encoder with xHE-AAC | 23 → 4.7 KB | 117 → 140 KB |

- **Startup:** the first decoder opens in under 1 ms instead of about 0.6 s.
- **Heap:** encoding xHE-AAC speech takes about 5 KB less.
- **Speed:** unchanged on the S3. On the classic ESP32, decoding takes 10 to 40% longer and encoding up to about 20%, both still in real time. You can [keep the busiest tables in RAM](/docs/libfaad#tables-in-flash).

## xHE-AAC on ESP32 {#xhe-aac}

xHE-AAC [scores higher than HE-AAC](/docs/aac-benchmark#xhe-aac-quality) at low bitrates, and has a speech mode for mono voice. It needs FAAC 3.2 or later, and [the encoder is off by default](#recording-aac-faac).

| | ESP32-S3 | Classic ESP32 |
| :--- | ---: | ---: |
| Decode 16 kHz mono speech, 16 kbps | 23× | 20× |
| Encode 16 kHz mono speech, 16 kbps | 3.2× | 2.9× |
| Encode 24 kHz mono speech, 24 kbps | 2.3× | 2.0× |
| Encode 48 kHz mono music, 24 kbps | 8.8× | 6.7× |

- **Encoding speech takes a third to half of a core.** AAC-LC encodes the same voice at 15 to 23×, at a lower score.
- **Not every player decodes it.** FFmpeg 9.1 does not play the speech mode. Check [players](/docs/comparison#opus-xhe-aac-and-other-alternatives) and [patents](/docs/comparison#patent-status-by-aac-profile) first.
- **The C6** decodes 16 kHz speech at 1.7×, and is too slow for the rest.

## Common questions

### Can an ESP32 encode AAC?

Yes. The ESP32-S3 and the classic ESP32 encode stereo AAC-LC, HE-AAC and xHE-AAC in real time without PSRAM. The ESP32-C6 manages mono AAC-LC voice.

### Does FAAC encode HE-AAC v2 on ESP32?

Yes, if you build with `encoder-ps`: at about 3× real time on the ESP32-S3 and 2× on the classic ESP32. It takes 85 KB of heap. Before FAAC 3.2 it took 184 KB, too much for a classic ESP32.

### Does HE-AAC v2 decode on a classic ESP32?

Yes, at about 4.8× real time. It takes 112 KB of internal RAM in a build for two channels.

### Do I need PSRAM?

Not for the codec alone. You may need it if Wi-Fi, Bluetooth and your app leave too little internal RAM.

### Can I use AAC on an ESP8266?

Only to decode AAC-LC, with the Helix port in [ESP8266Audio](https://github.com/earlephilhower/ESP8266Audio). Helix also supports HE-AAC v1, but that port leaves it out on the ESP8266, which has too little RAM. We know of no tested encoder.

### Does FAAD support multichannel on ESP32?

Yes. On the ESP32-S3, a two-channel build mixes 5.1 AAC-LC down to stereo at 6.2× real time in 49 KB of heap. Decoding all six channels takes 145 KB, at 4.5×.

## Benchmark notes

- **Code:** a FAAC 3.2 pre-release (`f58a8c8b`), measured on December 30, 2026 with ESP-IDF 5.5.5, `-O2` and the settings under [Start building](#start-building). Encoding xHE-AAC speech, and the size of that encoder, are from a build one day newer.
- **Boards:** ESP32-S3 rev 0.2, ESP32-C6 rev 0.2 and classic ESP32 rev 1.0. Nothing else was running, not even Wi-Fi.
- **Clips:** stereo AAC-LC at 128 kbps, HE-AAC v1 and xHE-AAC at 48 kbps, HE-AAC v2 at 32 kbps. Encoder clips on the classic ESP32 were 0.3 seconds long. The 5.1 clip was mixed from stereo, so real surround can be slower.
- **RAM ranges** cover different bitrates and boards; the classic ESP32 needs the most to decode.
- **Flash and static RAM** are for the ESP32-S3. The C6 needs more flash, 196 KB for a default decoder. The library alone builds a few KB larger with the CMake files above.
- **Correctness:** decoded audio matched the desktop decoder on every mono and stereo clip.
