#define NEED_BYTESWAP
#include "headers.h"
#include "fmt.h"
#include "song.h"
#include "tables.h"
#include "log.h"

#include <stdint.h>
#include <string.h>

#pragma pack(push, 1)
typedef struct mtm_header {
    char filever[4];
    char title[20];
    uint16_t ntracks;
    uint8_t last_pattern;
    uint8_t last_order;
    uint16_t msglen;
    uint8_t nsamples;
    uint8_t flags;
    uint8_t rows;
    uint8_t nchannels;
    uint8_t panpos[32];
} mtm_header_t;

typedef struct mtm_sample {
    char name[22];
    uint32_t length, loop_start, loop_end;
    uint8_t finetune, volume, flags;
} mtm_sample_t;
#pragma pack(pop)

int fmt_mtm_read_info(dmoz_file_t *file, const uint8_t *data, size_t length)
{
    if (!(length > 24 && memcmp(data, "MTM", 3) == 0))
        return 0;

    file->description = "MultiTracker Module";
    file->title = strn_dup((const char *)data + 4, 20);
    file->type = TYPE_MODULE_MOD;
    return 1;
}

static void mtm_unpack_track(const uint8_t *b, song_note_t *note, int rows)
{
    int n;

    for (n = 0; n < rows; n++, note++, b += 3) {
        note->note = ((b[0] & 0xfc) ? ((b[0] >> 2) + 36 + 1) : NOTE_NONE);
        note->instrument = ((b[0] & 0x3) << 4) | (b[1] >> 4);
        note->voleffect = VOLFX_NONE;
        note->volparam = 0;
        note->effect = b[1] & 0xf;
        note->param = b[2];
        if (note->effect == 0xa && (note->param & 0xf0))
            note->param &= 0xf0;
        csf_import_mod_effect(note, 0);
    }
}

int fmt_mtm_load_song(song_t *song, slurp_t *fp, unsigned int lflags)
{
    uint8_t b[192];
    uint8_t nchan, nord, npat, nsmp;
    uint16_t ntrk, comment_len;
    int n, pat, chan, smp, rows, todo = 0;
    song_note_t *note;
    uint16_t tmp;
    uint32_t tmplong;
    song_note_t **trackdata = NULL, *tracknote;
    song_sample_t *sample;

    if (slurp_read(fp, b, 3) != 3 || memcmp(b, "MTM", 3) != 0)
        return LOAD_UNSUPPORTED;

    n = slurp_getc(fp);
    if (n == EOF)
        return LOAD_FORMAT_ERROR;

    snprintf(song->tracker_id, sizeof(song->tracker_id), "MultiTracker %d.%d", n >> 4, n & 0xf);

    if (slurp_read(fp, song->title, 20) != 20)
        return LOAD_FORMAT_ERROR;
    song->title[20] = 0;

    if (slurp_read(fp, &ntrk, 2) != 2)
        return LOAD_FORMAT_ERROR;
    ntrk = bswapLE16(ntrk);

    npat = slurp_getc(fp);
    nord = slurp_getc(fp);
    if (npat == EOF || nord == EOF)
        return LOAD_FORMAT_ERROR;
    nord++;

    if (slurp_read(fp, &comment_len, 2) != 2)
        return LOAD_FORMAT_ERROR;
    comment_len = bswapLE16(comment_len);

    nsmp = slurp_getc(fp);
    if (slurp_getc(fp) == EOF) // attribute byte (unused)
        return LOAD_FORMAT_ERROR;

    rows = slurp_getc(fp);
    nchan = slurp_getc(fp);
    if (rows == EOF || nchan == EOF)
        return LOAD_FORMAT_ERROR;

    if (rows != 64)
        todo |= 64;
    rows = MIN(rows, 64);

    for (n = 0; n < 32; n++) {
        int pan = slurp_getc(fp);
        if (pan == EOF)
            return LOAD_FORMAT_ERROR;
        pan &= 0xf;
        pan = SHORT_PANNING(pan);
        pan *= 4;
        song->channels[n].panning = pan;
    }
    for (n = nchan; n < MAX_CHANNELS; n++)
        song->channels[n].flags = CHN_MUTE;

    if (nsmp > MAX_SAMPLES) {
        log_appendf(4, " Warning: Too many samples");
    }
    for (n = 1, sample = song->samples + 1; n <= nsmp; n++, sample++) {
        if (n > MAX_SAMPLES) {
            if (slurp_seek(fp, 37, SEEK_CUR) == -1)
                return LOAD_FORMAT_ERROR;
            continue;
        }

        char name[23];
        if (slurp_read(fp, name, 22) != 22)
            return LOAD_FORMAT_ERROR;
        name[22] = '\0';
        strncpy(sample->name, name, sizeof(sample->name) - 1);
        sample->name[sizeof(sample->name) - 1] = '\0';

        if (slurp_read(fp, &tmplong, 4) != 4)
            return LOAD_FORMAT_ERROR;
        sample->length = bswapLE32(tmplong);

        if (slurp_read(fp, &tmplong, 4) != 4)
            return LOAD_FORMAT_ERROR;
        sample->loop_start = bswapLE32(tmplong);

        if (slurp_read(fp, &tmplong, 4) != 4)
            return LOAD_FORMAT_ERROR;
        sample->loop_end = bswapLE32(tmplong);

        if ((sample->loop_end - sample->loop_start) > 2) {
            sample->flags |= CHN_LOOP;
        } else {
            sample->loop_start = 0;
            sample->loop_end = 0;
        }

        int finetune = slurp_getc(fp);
        if (finetune == EOF)
            return LOAD_FORMAT_ERROR;
        song->samples[n].c5speed = MOD_FINETUNE(finetune);

        int volume = slurp_getc(fp);
        if (volume == EOF)
            return LOAD_FORMAT_ERROR;
        sample->volume = volume * 4;

        sample->global_volume = 64;

        int flags = slurp_getc(fp);
        if (flags == EOF)
            return LOAD_FORMAT_ERROR;
        if (flags & 1) {
            todo |= 16;
            sample->flags |= CHN_16BIT;
            sample->length >>= 1;
            sample->loop_start >>= 1;
            sample->loop_end >>= 1;
        }

        song->samples[n].vib_type = 0;
        song->samples[n].vib_rate = 0;
        song->samples[n].vib_depth = 0;
        song->samples[n].vib_speed = 0;
    }

    if (slurp_read(fp, song->orderlist, 128) != 128)
        return LOAD_FORMAT_ERROR;
    memset(song->orderlist + nord, ORDER_LAST, MAX_ORDERS - nord);

    trackdata = calloc(ntrk, sizeof(song_note_t *));
    if (!trackdata)
        return LOAD_ALLOC_ERROR;

    for (n = 0; n < ntrk; n++) {
        if (slurp_read(fp, b, 3 * rows) != 3 * rows) {
            for (int i = 0; i < n; i++)
                free(trackdata[i]);
            free(trackdata);
            return LOAD_FORMAT_ERROR;
        }
        trackdata[n] = calloc(rows, sizeof(song_note_t));
        if (!trackdata[n]) {
            for (int i = 0; i < n; i++)
                free(trackdata[i]);
            free(trackdata);
            return LOAD_ALLOC_ERROR;
        }
        mtm_unpack_track(b, trackdata[n], rows);
    }

    if (npat >= MAX_PATTERNS) {
        log_appendf(4, " Warning: Too many patterns");
    }
    for (pat = 0; pat <= npat; pat++) {
        if (pat >= MAX_PATTERNS) {
            if (slurp_seek(fp, 64, SEEK_CUR) == -1) {
                for (n = 0; n < ntrk; n++)
                    free(trackdata[n]);
                free(trackdata);
                return LOAD_FORMAT_ERROR;
            }
            continue;
        }

        song->patterns[pat] = csf_allocate_pattern(MAX(rows, 32));
        if (!song->patterns[pat]) {
            for (n = 0; n < ntrk; n++)
                free(trackdata[n]);
            free(trackdata);
            return LOAD_ALLOC_ERROR;
        }
        song->pattern_size[pat] = song->pattern_alloc_size[pat] = 64;

        for (chan = 0; chan < 32; chan++) {
            if (slurp_read(fp, &tmp, 2) != 2) {
                for (n = 0; n < ntrk; n++)
                    free(trackdata[n]);
                free(trackdata);
                return LOAD_FORMAT_ERROR;
            }
            tmp = bswapLE16(tmp);
            if (tmp == 0) {
                continue;
            } else if (tmp > ntrk) {
                for (n = 0; n < ntrk; n++)
                    free(trackdata[n]);
                free(trackdata);
                return LOAD_FORMAT_ERROR;
            }
            note = song->patterns[pat] + chan;
            tracknote = trackdata[tmp - 1];
            for (n = 0; n < rows; n++, tracknote++, note += MAX_CHANNELS)
                *note = *tracknote;
        }
        if (rows < 32) {
            note = song->patterns[pat] + 64 * (rows - 1);
            while (note->effect || note->param)
                note++;
            note->effect = FX_PATTERNBREAK;
        }
    }

    for (n = 0; n < ntrk; n++)
        free(trackdata[n]);
    free(trackdata);

    read_lined_message(song->message, fp, comment_len, 40);

    if (!(lflags & LOAD_NOSAMPLES)) {
        for (smp = 1; smp <= nsmp && smp <= MAX_SAMPLES; smp++) {
            uint32_t ssize;

            if (song->samples[smp].length == 0)
                continue;
            ssize = csf_read_sample(song->samples + smp,
                (SF_LE | SF_PCMU | SF_M
                 | ((song->samples[smp].flags & CHN_16BIT) ? SF_16 : SF_8)),
                fp->data + fp->pos, fp->length - fp->pos);
            if (slurp_seek(fp, ssize, SEEK_CUR) == -1)
                return LOAD_FORMAT_ERROR;
        }
    }

    song->flags = SONG_ITOLDEFFECTS | SONG_COMPATGXX;

    if (todo & 64)
        log_appendf(2, " TODO: test this file with other players (beats per track != 64)");
    if (todo & 16)
        log_appendf(2, " TODO: double check 16 bit sample loading");

    return LOAD_SUCCESS;
}
