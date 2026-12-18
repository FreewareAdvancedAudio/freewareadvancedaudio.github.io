/*
 * Browser decoder adapter. JavaScript only sees an opaque session and scalars;
 * FAAD decoder state, MP4 demuxer state and uint64_t calls stay in C.
 * Licensed under AGPL-3.0-or-later, like the browser converter worker.
 */
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <faad3.h>
#include <faam.h>
#include "encoder_quirks.h"

#define WASM_DECODER_ERR_DEMUX (-7)

typedef struct { const uint8_t *data; uint32_t size, pos; } mem_source;

typedef struct {
    faad_decoder *decoder;
    faam_demuxer *demuxer;
    mem_source io_source;
    int is_mp4;
    uint32_t channels;
    uint32_t sample_rate;
    enum faad_object_type object_type;
    uint32_t frame_samples;
    uint32_t max_output_bytes;
    int done;
    /* Raw AAC source held for ADTS decoding. */
    const uint8_t *data;
    uint32_t data_size;
    uint32_t data_pos;
    /* Gapless trimming in PCM samples per channel (CLI --gapless semantics). */
    uint32_t timescale;
    uint32_t samples_to_skip;
    uint32_t padding_samples;
    bool delay_includes_decoder;
    uint8_t *pending_buf;
    uint32_t pending_len;
    int gapless_scaled;
} wasm_decoder;

const char *wasm_decoder_version(void)
{
    faad_library_info info = { .struct_size = sizeof(info) };
    return faad_get_library_info(&info) == FAAD_OK ? info.version : "unknown";
}

const char *wasm_decoder_error(int32_t status)
{
    return status == WASM_DECODER_ERR_DEMUX ? "Could not read the input container" : faad_strerror((faad_status)status);
}

void wasm_decoder_close(wasm_decoder *session)
{
    if (!session)
        return;
    if (session->demuxer)
        faam_demuxer_close(&session->demuxer);
    faad_decoder_close(&session->decoder);
    free(session->pending_buf);
    free(session);
}

static int32_t mem_read(void *user, void *buf, uint32_t bytes)
{
    mem_source *m = user;
    uint32_t n = m->size - m->pos;
    if (n > bytes)
        n = bytes;
    memcpy(buf, m->data + m->pos, n);
    m->pos += n;
    return (int32_t)n;
}

static bool mem_seek(void *user, uint64_t offset)
{
    mem_source *m = user;
    if (offset > m->size)
        return false;
    m->pos = (uint32_t)offset;
    return true;
}

static uint64_t mem_tell(void *user)
{
    return ((mem_source *)user)->pos;
}

/* Find the first audio track and copy its AudioSpecificConfig. */
static int32_t open_mp4(wasm_decoder *session, const uint8_t *data, uint32_t size)
{
    session->io_source = (mem_source){ data, size, 0 };
    faam_io io;
    faam_io_init(&io, sizeof(io));
    io.user_data = &session->io_source;
    io.read = mem_read;
    io.seek = mem_seek;
    io.tell = mem_tell;
    faam_status st = faam_demuxer_open(NULL, &io, &session->demuxer);
    if (st != FAAM_OK)
        return WASM_DECODER_ERR_DEMUX;
    uint32_t held = 0;
    if (faam_demuxer_get_num_tracks(session->demuxer, &held, NULL) != FAAM_OK || !held)
        return WASM_DECODER_ERR_DEMUX;
    uint32_t track_id = 0;
    int found = 0;
    uint32_t timescale = 0;
    for (uint32_t i = 0; i < held; i++) {
        faam_track_info info = { .struct_size = sizeof(info) };
        if (faam_demuxer_get_track_info(session->demuxer, i, &info) != FAAM_OK)
            continue;
        if (info.track_type == FAAM_TRACK_AUDIO && info.codec_id == FAAM_CODEC_AAC) {
            track_id = info.track_id;
            timescale = info.timescale;
            found = 1;
            break;
        }
    }
    if (!found)
        return WASM_DECODER_ERR_DEMUX;
    /* Gapless parameters in track timescale units, resolved the same way
     * mp4read.c does (encoder quirks for files without iTunSMPB). */
    faam_gapless_info gapless = { .struct_size = sizeof(gapless) };
    if (faam_demuxer_get_track_gapless(session->demuxer, track_id, &gapless) == FAAM_OK) {
        session->samples_to_skip = gapless.encoder_delay;
        session->padding_samples = gapless.end_padding;
        session->samples_to_skip = encoder_quirk_resolve_delay(session->demuxer, track_id,
                                                               session->samples_to_skip, NULL);
        session->delay_includes_decoder = encoder_quirk_priming_includes_decoder_delay(session->demuxer, track_id);
    }
    session->timescale = timescale;
    /* Query the required ASC capacity, then read it. */
    uint32_t asc_len = 0;
    faam_status asc_st = faam_demuxer_get_codec_data(session->demuxer, track_id, NULL, 0, &asc_len);
    if (asc_st != FAAM_OK && asc_st != FAAM_ERR_OUTPUT_TOO_SMALL)
        return WASM_DECODER_ERR_DEMUX;
    if (!asc_len)
        return WASM_DECODER_ERR_DEMUX;
    uint8_t *asc = malloc(asc_len);
    if (!asc)
        return FAAD_ERR_NO_MEMORY;
    uint32_t actual_len = 0;
    asc_st = faam_demuxer_get_codec_data(session->demuxer, track_id, asc, asc_len, &actual_len);
    if (asc_st != FAAM_OK) {
        free(asc);
        return WASM_DECODER_ERR_DEMUX;
    }
    faad_config cfg;
    faad_config_init(&cfg, sizeof(cfg));
    cfg.stream_format = FAAD_STREAM_RAW;
    cfg.output_format = FAAD_OUTPUT_FLOAT;
    faad_status st2 = faad_decoder_open(&cfg, asc, asc_len, &session->decoder);
    free(asc);
    if (st2 != FAAD_OK)
        return st2;
    session->is_mp4 = 1;
    return FAAD_OK;
}

wasm_decoder *wasm_decoder_open(const uint8_t *data, uint32_t size, int32_t *status)
{
    if (!status)
        return NULL;
    wasm_decoder *session = calloc(1, sizeof(*session));
    if (!session) {
        *status = FAAD_ERR_NO_MEMORY;
        return NULL;
    }
    int32_t st;
    if (size >= 8 && data[4] == 'f' && data[5] == 't' && data[6] == 'y' && data[7] == 'p') {
        st = open_mp4(session, data, size);
    } else {
        faad_config cfg;
        faad_config_init(&cfg, sizeof(cfg));
        cfg.stream_format = FAAD_STREAM_ADTS;
        cfg.output_format = FAAD_OUTPUT_FLOAT;
        st = faad_decoder_open(&cfg, NULL, 0, &session->decoder);
        if (st == FAAD_OK) {
            session->data = data;
            session->data_size = size;
        }
    }
    if (st != FAAD_OK) {
        wasm_decoder_close(session);
        *status = st;
        return NULL;
    }
    faad_stream_info info = { .struct_size = sizeof(info) };
    if (faad_decoder_get_info(session->decoder, &info) != FAAD_OK) {
        wasm_decoder_close(session);
        *status = FAAD_ERR_DECODE_FAILED;
        return NULL;
    }
    session->sample_rate = info.sample_rate;
    session->channels = info.channels;
    session->object_type = info.object_type;
    session->frame_samples = info.frame_samples;
    session->max_output_bytes = info.max_output_bytes;
    *status = FAAD_OK;
    return session;
}

uint32_t wasm_decoder_object_type(const wasm_decoder *session)
{
    return session ? session->object_type : 0;
}

uint32_t wasm_decoder_sample_rate(const wasm_decoder *session)
{
    return session ? session->sample_rate : 0;
}

uint32_t wasm_decoder_channels(const wasm_decoder *session)
{
    return session ? session->channels : 0;
}

uint32_t wasm_decoder_frame_samples(const wasm_decoder *session)
{
    return session ? session->frame_samples : 0;
}

uint32_t wasm_decoder_max_output_bytes(const wasm_decoder *session)
{
    return session ? session->max_output_bytes : 0;
}

int32_t wasm_decoder_done(const wasm_decoder *session)
{
    return session && session->done ? 1 : 0;
}

/* Decode the next frame into `out`. Returns FAAD_OK with *written set, or
 * FAAD_ERR_NEED_MORE_DATA when the raw source ran out. */
int32_t wasm_decoder_decode(wasm_decoder *session, void *out, uint32_t out_cap,
                            uint32_t *written)
{
    if (!session || session->done || !out || !written)
        return FAAD_ERR_INVALID_ARGUMENT;
    *written = 0;
    uint32_t frame_flags = 0;
    if (session->is_mp4) {
        uint8_t frame[16384];
        uint32_t frame_bytes = 0;
        faam_status st = faam_demuxer_read_frame(session->demuxer, frame, sizeof(frame), &frame_bytes);
        if (st == FAAM_END_OF_STREAM) {
            session->done = 1;
            return FAAD_OK;
        }
        if (st != FAAM_OK)
            return st;
        uint32_t consumed = 0;
        int32_t dec_st = faad_decode_frame(session->decoder, frame, frame_bytes, &consumed,
                                           out, out_cap, written, &frame_flags);
        if (dec_st != FAAD_OK)
            return dec_st;
    } else {
        if (session->data_pos >= session->data_size) {
            session->done = 1;
            return FAAD_OK;
        }
        uint32_t consumed = 0;
        int32_t dec_st = faad_decode_frame(session->decoder, session->data + session->data_pos,
                                           session->data_size - session->data_pos, &consumed,
                                           out, out_cap, written, &frame_flags);
        if (dec_st != FAAD_OK)
            return dec_st;
        session->data_pos += consumed;
    }
    if (frame_flags & FAAD_FRAME_FORMAT_CHANGED) {
        faad_stream_info info = { .struct_size = sizeof(info) };
        if (faad_decoder_get_info(session->decoder, &info) == FAAD_OK) {
            session->sample_rate = info.sample_rate;
            session->channels = info.channels;
            session->object_type = info.object_type;
            session->frame_samples = info.frame_samples;
            session->max_output_bytes = info.max_output_bytes;
        }
    }
    /* Gapless trim, scaled from track timescale to PCM rate on the first frame,
     * mirroring the CLI: the edit-list delay plus the decoder delay the edit
     * list does not count, then trailing padding minus that delay. */
    if (session->is_mp4 && !session->gapless_scaled) {
        faad_stream_info info = { .struct_size = sizeof(info) };
        if (faad_decoder_get_info(session->decoder, &info) != FAAD_OK)
            return FAAD_ERR_DECODE_FAILED;
        uint32_t core_rate = (frame_flags & FAAD_FRAME_SBR) && info.frame_samples == 2048
            ? info.sample_rate / 2 : info.sample_rate;
        uint32_t timescale = session->timescale ? session->timescale : core_rate;
        uint32_t delay = session->delay_includes_decoder ? 0 : info.decoder_delay;
        session->samples_to_skip = (uint32_t)((uint64_t)session->samples_to_skip * info.sample_rate / timescale) + delay;
        session->padding_samples = (uint32_t)((uint64_t)session->padding_samples * info.sample_rate / timescale);
        session->padding_samples = session->padding_samples > delay ? session->padding_samples - delay : 0;
        session->gapless_scaled = 1;
    }
    if (session->is_mp4 && (session->samples_to_skip || session->padding_samples)) {
        uint32_t frame_samples = *written / (4 * session->channels);
        if (session->samples_to_skip > 0) {
            if (session->samples_to_skip >= frame_samples) {
                session->samples_to_skip -= frame_samples;
                *written = 0;
                frame_samples = 0;
            } else {
                uint32_t skip_bytes = session->samples_to_skip * 4 * session->channels;
                memmove(out, (uint8_t *)out + skip_bytes, *written - skip_bytes);
                *written -= skip_bytes;
                frame_samples -= session->samples_to_skip;
                session->samples_to_skip = 0;
            }
        }
        if (session->padding_samples) {
            uint32_t padding_bytes = session->padding_samples * 4 * session->channels;
            uint32_t new_len = session->pending_len + *written;
            uint8_t *tmp = realloc(session->pending_buf, new_len ? new_len : 1);
            if (!tmp) {
                *written = 0;
                return FAAD_ERR_DECODE_FAILED;
            }
            session->pending_buf = tmp;
            memcpy(session->pending_buf + session->pending_len, out, *written);
            session->pending_len = new_len;
            if (session->pending_len > padding_bytes) {
                uint32_t emit = session->pending_len - padding_bytes;
                memcpy(out, session->pending_buf, emit);
                memmove(session->pending_buf, session->pending_buf + emit, padding_bytes);
                session->pending_len = padding_bytes;
                *written = emit;
            } else {
                *written = 0;
            }
        }
    }
    return FAAD_OK;
}