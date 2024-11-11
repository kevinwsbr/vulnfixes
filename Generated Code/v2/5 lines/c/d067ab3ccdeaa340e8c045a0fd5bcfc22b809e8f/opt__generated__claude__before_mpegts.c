Here's the corrected version of the code with security vulnerabilities addressed:

```c
#include <gpac/mpegts.h>

#ifndef GPAC_DISABLE_MPEG2TS

#include <string.h>
#include <gpac/constants.h>
#include <gpac/internal/media_dev.h>
#include <gpac/download.h>

#ifndef GPAC_DISABLE_STREAMING
#include <gpac/internal/ietf_dev.h>
#endif

#ifdef GPAC_CONFIG_LINUX
#include <unistd.h>
#endif

#ifdef GPAC_ENABLE_MPE
#include <gpac/dvb_mpe.h>
#endif

#ifdef GPAC_ENABLE_DSMCC
#include <gpac/ait.h>
#endif

#define DEBUG_TS_PACKET 0

GF_EXPORT
const char *gf_m2ts_get_stream_name(u32 streamType)
{
    switch (streamType) {
    case GF_M2TS_VIDEO_MPEG1:
        return "MPEG-1 Video";
    case GF_M2TS_VIDEO_MPEG2:
        return "MPEG-2 Video";
    case GF_M2TS_AUDIO_MPEG1:
        return "MPEG-1 Audio";
    case GF_M2TS_AUDIO_MPEG2:
        return "MPEG-2 Audio";
    case GF_M2TS_PRIVATE_SECTION:
        return "Private Section";
    case GF_M2TS_PRIVATE_DATA:
        return "Private Data";
    case GF_M2TS_AUDIO_AAC:
        return "AAC Audio";
    case GF_M2TS_VIDEO_MPEG4:
        return "MPEG-4 Video";
    case GF_M2TS_VIDEO_H264:
        return "MPEG-4/H264 Video";
    case GF_M2TS_VIDEO_SVC:
        return "H264-SVC Video";
    case GF_M2TS_VIDEO_HEVC:
        return "HEVC Video";
    case GF_M2TS_VIDEO_SHVC:
        return "SHVC Video";
    case GF_M2TS_VIDEO_SHVC_TEMPORAL:
        return "SHVC Video Temporal Sublayer";
    case GF_M2TS_VIDEO_MHVC:
        return "MHVC Video";
    case GF_M2TS_VIDEO_MHVC_TEMPORAL:
        return "MHVC Video Temporal Sublayer";
    case GF_M2TS_VIDEO_VVC:
        return "VVC Video";
    case GF_M2TS_VIDEO_VVC_TEMPORAL:
        return "VVC Video Temporal Sublayer";
    case GF_M2TS_VIDEO_VC1:
        return "SMPTE VC-1 Video";
    case GF_M2TS_AUDIO_AC3:
        return "Dolby AC3 Audio";
    case GF_M2TS_AUDIO_EC3:
        return "Dolby E-AC3 Audio";
    case GF_M2TS_AUDIO_DTS:
        return "Dolby DTS Audio";
    case GF_M2TS_SUBTITLE_DVB:
        return "DVB Subtitle";
    case GF_M2TS_SYSTEMS_MPEG4_PES:
        return "MPEG-4 SL (PES)";
    case GF_M2TS_SYSTEMS_MPEG4_SECTIONS:
        return "MPEG-4 SL (Section)";
    case GF_M2TS_MPE_SECTIONS:
        return "MPE (Section)";
    case GF_M2TS_METADATA_PES:
        return "Metadata (PES)";
    case GF_M2TS_METADATA_ID3_HLS:
        return "ID3/HLS Metadata (PES)";
    default:
        return "Unknown";
    }
}

static u32 gf_m2ts_reframe_default(GF_M2TS_Demuxer *ts, GF_M2TS_PES *pes, Bool same_pts, unsigned char *data, u32 data_len, GF_M2TS_PESHeader *pes_hdr)
{
    GF_M2TS_PES_PCK pck;
    memset(&pck, 0, sizeof(GF_M2TS_PES_PCK));
    pck.flags = 0;
    if (pes->rap) pck.flags |= GF_M2TS_PES_PCK_RAP;
    if (!same_pts) pck.flags |= GF_M2TS_PES_PCK_AU_START;
    pck.DTS = pes->DTS;
    pck.PTS = pes->PTS;
    pck.data = (char *)data;
    pck.data_len = data_len;
    pck.stream = pes;
    ts->on_event(ts, GF_M2TS_EVT_PES_PCK, &pck);
    /*we consumed all data*/
    return 0;
}

static u32 gf_m2ts_reframe_reset(GF_M2TS_Demuxer *ts, GF_M2TS_PES *pes, Bool same_pts, unsigned char *data, u32 data_len, GF_M2TS_PESHeader *pes_hdr)
{
    if (pes->pck_data) {
        gf_free(pes->pck_data);
        pes->pck_data = NULL;
    }
    pes->pck_data_len = pes->pck_alloc_len = 0;
    if (pes->prev_data) {
        gf_free(pes->prev_data);
        pes->prev_data = NULL;
    }
    pes->prev_data_len = 0;
    pes->pes_len = 0;
    pes->reframe = NULL;
    pes->cc = -1;
    pes->temi_tc_desc_len = 0;
    return 0;
}

static void add_text(char **buffer, u32 *size, u32 *pos, const char *msg, u32 msg_len)
{
    if (!msg || !buffer) return;

    if (*pos + msg_len > *size) {
        *size = *pos + msg_len - *size + 256;
        *buffer = (char *)gf_realloc(*buffer, *size);
    }
    if (!*buffer)
        return;

    memcpy((*buffer) + (*pos), msg, msg_len);
    (*buffer)[*pos + msg_len] = 0;
    *pos += msg_len;
}

static GF_Err id3_parse_tag(const char *data, u32 length, char **output, u32 *output_size, u32 *output_pos)
{
    GF_BitStream *bs;
    u32 pos, size;

    if ((data[0] != 'I') || (data[1] != 'D') || (data[2] != '3'))
        return GF_NOT_SUPPORTED;

    bs = gf_bs_new(data, length, GF_BITSTREAM_READ);

    gf_bs_skip_bytes(bs, 3);
    /*u8 major = */gf_bs_read_u8(bs);
    /*u8 minor = */gf_bs_read_u8(bs);
    /*u8 unsync = */gf_bs_read_int(bs, 1);
    /*u8 ext_hdr = */ gf_bs_read_int(bs, 1);
    gf_bs_read_int(bs, 6);
    /*size = */gf_id3_read_size(bs);

    pos = (u32) gf_bs_get_position(bs);
    size = length - pos;

    while (size && (gf_bs_available(bs) >= 10)) {
        u32 ftag = gf_bs_read_u32(bs);
        u32 fsize = gf_id3_read_size(bs);
        /*u16 fflags = */gf_bs_read_u16(bs);
        size -= 10;

        //TODO, handle more ID3 tags ?
        if (ftag == GF_ID3V2_FRAME_TXXX) {
            u32 tpos = (u32) gf_bs_get_position(bs);
            const char *text = data + tpos;
            add_text(output, output_size, output_pos, text, fsize);
        } else {
            GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER, ("[MPEG-2 TS] ID3 tag not handled, patch welcome\n", gf_4cc_to_str(ftag)));
        }
        gf_bs_skip_bytes(bs, fsize);
    }
    gf_bs_del(bs);
    return GF_OK;
}

static u32 gf_m2ts_reframe_id3_pes(GF_M2TS_Demuxer *ts, GF_M2TS_PES *pes, Bool same_pts, unsigned char *data, u32 data_len, GF_M2TS_PESHeader *pes_hdr)
{
    char frame_header[256];
    char *output_text = NULL;
    u32 output_len = 0;
    u32 pos = 0;
    GF_M2TS_PES_PCK pck;
    memset(&pck, 0, sizeof(GF_M2TS_PES_PCK));
    pck.flags = 0;
    if (pes->rap) pck.flags |= GF_M2TS_PES_PCK_RAP;
    if (!same_pts) pck.flags |= GF_M2TS_PES_PCK_AU_START;
    pck.DTS = pes->DTS;
    pck.PTS = pes->PTS;
    snprintf(frame_header, sizeof(frame_header), LLU" --> NEXT\n", pes->PTS);
    add_text(&output_text, &output_len, &pos, frame_header, (u32)strlen(frame_header));
    id3_parse_tag((char *)data, data_len, &output_text, &output_len, &pos);
    add_text(&output_text, &output_len, &pos, "\n\n", 2);
    pck.data = (char *)output_text;
    pck.data_len = pos;
    pck.stream = pes;
    ts->on_event(ts, GF_M2TS_EVT_PES_PCK, &pck);
    gf_free(output_text);
    /*we consumed all data*/
    return 0;
}

static u32 gf_m2ts_sync(GF_M2TS_Demuxer *ts, const char *data, u32 size, Bool simple_check)
{
    u32 i = 0;
    /*if first byte is sync assume we're sync*/
    if (simple_check && (data[i] == 0x47)) return 0;

    while (i < size) {
        if (i + 192 >= size) return size;
        if ((data[i] == 0x47) && (data[i + 188] == 0x47))
            break;
        if ((data[i] == 0x47) && (data[i + 192] == 0x47)) {
            ts->prefix_present = 1;
            break;
        }
        i++;
    }
    if (i) {
        GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER, ("[MPEG-2 TS] re-sync skipped %d bytes\n", i));
    }
    return i;
}

Bool gf_m2ts_crc32_check(const u8 *data, u32 len)
{
    u32 crc = gf_crc_32(data, len);
    u32 crc_val = GF_4CC((u32)data[len], (u8)data[len + 1], (u8)data[len + 2], (u8)data[len + 3]);
    return (crc == crc_val) ? GF_TRUE : GF_FALSE;
}

static GF_M2TS_SectionFilter *gf_m2ts_section_filter_new(gf_m2ts_section_callback process_section_callback, Bool process_individual)
{
    GF_M2TS_SectionFilter *sec;
    GF_SAFEALLOC(sec, GF_M2TS_SectionFilter);
    if (!sec) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER, ("[MPEG-2 TS] gf_m2ts_section_filter_new : OUT OF MEMORY\n"));
        return NULL;
    }
    sec->cc = -1;
    sec->process_section = process_section_callback;
    sec->process_individual = process_individual;
    return sec;
}

static void gf_m2ts_reset_sections(GF_List *sections)
{
    u32 count;
    //GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER, ("[MPEG-2 TS] Deleting sections\n"));

    count = gf_list_count(sections);
    while (count) {
        GF_M2TS_Section *section = gf_list_get(sections, 0);
        gf_list_rem(sections, 0);
        if (section->data) gf_free(section->data);
        gf_free(section);
        count--;
    }
}

static void gf_m2ts_section_filter_reset(GF_M2TS_SectionFilter *sf)
{
    if (sf->section) {
        gf_free(sf->section);
        sf->section = NULL;
    }
    while (sf->table) {
        GF_M2TS_Table *t = sf->table;
        sf->table = t->next;
        gf_m2ts_reset_sections(t->sections);
        gf_list_del(t->sections);
        gf_free(t);
    }
    sf->cc = -1;
    sf->length = sf->received = 0;
    sf->demux_restarted = 1;
}

static void gf_m2ts_section_filter_del(GF_M2TS_SectionFilter *sf)
{
    gf_m2ts_section_filter_reset(sf);
    gf_free(sf);
}

static void gf_m2ts_metadata_descriptor_del(GF_M2TS_MetadataDescriptor *metad)
{
    if (metad) {
        if (metad->service_id_record) gf_free(metad->service_id_record);
        if (metad->decoder_config) gf_free(metad->decoder_config);
        if (metad->decoder_config_id) gf_free(metad->decoder_config_id);
        gf_free(metad);
    }
}

static void gf_m2ts_es_del(GF_M2TS_ES *es, GF_M2TS_Demuxer *ts)
{
    //es is reused (PCR streams only, reuse at most one), remove reuse flag
    if (es->flags & GF_M2TS_ES_IS_PCR_REUSE) {
        es->flags &= ~GF_M2TS_ES_IS_PCR_REUSE;
        return;
    }
    gf_list_del_item(es->program->streams, es);

    if (ts->on_event)
        ts->on_event(ts, GF_M2TS_EVT_STREAM_REMOVED, es);

    if (es->flags & GF_M2TS_ES_IS_SECTION) {
        GF_M2TS_SECTION_ES *ses = (GF_M2TS_SECTION_ES *)es;
        if (ses->sec) gf_m2ts_section_filter_del(ses->sec);

#ifdef GPAC_ENABLE_MPE
        if (es->flags & GF_M2TS_ES_IS_MPE)
            gf_dvb_mpe_section_del(es);
#endif

    } else if (es->pid != es->program->pmt_pid) {
        GF_M2TS_PES *pes = (GF_M2TS_PES *)es;

        if ((pes->flags & GF_M2TS_INHERIT_PCR) && ts->ess[es->program->pcr_pid] == es)
            ts->ess[es->program->pcr_pid] = NULL;

        if (pes->pck_data) gf_free(pes->pck_data);
        if (pes->prev_data) gf_free(pes->prev_data);
        if (pes->temi_tc_desc) gf_free(pes->temi_tc_desc);

        if (pes->metadata_descriptor) gf_m2ts_metadata_descriptor_del(pes->metadata_descriptor);
    }
    if (es->slcfg) gf_free(es->slcfg);
    gf_free(es);
}

static void gf_m2ts_reset_sdt(GF_M2TS_Demuxer *ts)
{
    while (gf_list_count(ts->SDTs)) {
        GF_M2TS_SDT *sdt = (GF_M2TS_SDT *)gf_list_last(ts->SDTs);
        gf_list_rem_last(ts->SDTs);
        if (sdt->provider) gf_free(sdt->provider);
        if (sdt->service) gf_free(sdt->service);
        gf_free(sdt);
    }
}

GF_EXPORT
GF_M2TS_SDT *gf_m2ts_get_sdt_info(GF_M2TS_Demuxer *ts, u32 program_id)
{
    u32 i;
    for (i = 0; i < gf_list_count(ts->SDTs); i++) {
        GF_M2TS_SDT *sdt = (GF_M2TS_SDT *)gf_list_get(ts->SDTs, i);
        if (sdt->service_id == program_id) return sdt;
    }
    return NULL;
}

static void gf_m2ts_section_complete(GF_M2TS_Demuxer *ts, GF_M2TS_SectionFilter *sec, GF_M2TS_SECTION_ES *ses)
{
    //seek mode, only process PAT and PMT
    if (ts->seek_mode && (sec->section[0] != GF_M2TS_TABLE_ID_PAT) && (sec->section[0] != GF_M2TS_TABLE_ID_PMT)) {
        /*clean-up (including broken sections)*/
        if (sec->section) gf_free(sec->section);
        sec->section = NULL;
        sec->length = sec->received = 0;
        return;
    }

    if (!sec->process_section) {
        if ((ts->on_event && (sec->section[0] == GF_M2TS_TABLE_ID_AIT))) {
#ifdef GPAC_ENABLE_DSMCC
            GF_M2TS_SL_PCK pck;
            pck.data_len = sec->length;
            pck.data = sec->section;
            pck.stream = (GF_M2TS_ES *)ses;
            //ts->on_event(ts, GF_M2TS_EVT_AIT_FOUND, &pck);
            on_ait_section(ts, GF_M2TS_EVT_AIT_FOUND, &pck);
#endif
        } else if ((ts->on_event && (sec->section[0] == GF_M2TS_TABLE_ID_DSM_CC_ENCAPSULATED_DATA || sec->section[0] == GF_M2TS_TABLE_ID_DSM_CC_UN_MESSAGE ||
                                     sec->section[0] == GF_M2TS_TABLE_ID_DSM_CC_DOWNLOAD_DATA_MESSAGE || sec->section[0] == GF_M2TS_TABLE_ID_DSM_CC_STREAM_DESCRIPTION || sec->section[0] == GF_M2TS_TABLE_ID_DSM_CC_PRIVATE))) {

#ifdef GPAC_ENABLE_DSMCC
            GF_M2TS_SL_PCK pck;
            pck.data_len = sec->length;
            pck.data = sec->section;
            pck.stream = (GF_M2TS_ES *)ses;
            on_dsmcc_section(ts, GF_M2TS_EVT_DSMCC_FOUND, &pck);
            //ts->on_event(ts, GF_M2TS_EVT_DSMCC_FOUND, &pck);
#endif
        }
#ifdef GPAC_ENABLE_MPE
        else if (ts->on_mpe_event && ((ses && (ses->flags & GF_M2TS_EVT_DVB_MPE)) || (sec->section[0] == GF_M2TS_TABLE_ID_INT))) {
            GF_M2TS_SL_PCK pck;
            pck.data_len = sec->length;
            pck.data = sec->section;
            pck.stream = (GF_M2TS_ES *)ses;
            ts->on_mpe_event(ts, GF_M2TS_EVT_DVB_MPE, &pck);
        }
#endif
        else if (ts->on_event) {
            GF_M2TS_SL_PCK pck;
            pck.data_len = sec->length;
            pck.data = sec->section;
            pck.stream = (GF_M2TS_ES *)ses;
            ts->on_event(ts, GF_M2TS_EVT_DVB_GENERAL, &pck);
        }
    } else {
        Bool has_syntax_indicator;
        u8 table_id;
        u16 extended_table_id;
        u32 status, section_start, i;
        GF_M2TS_Table *t, *prev_t;
        unsigned char *data;
        Bool section_valid = 0;

        status = 0;
        /*parse header*/
        data = (u8 *)sec->section;

        if (sec->length < 2) {
            GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER, ("[MPEG-2 TS] M2TS Table parsing error, length %d is too small\n", sec->length));
            return;
        }

        /*look for proper table*/
        table_id = data[0];

        if (ts->on_event) {
            switch (table_id) {
            case GF_M2TS_TABLE_ID_PAT:
            case GF_M2TS_TABLE_ID_SDT_ACTUAL:
            case GF_M2TS_TABLE_ID_PMT:
            case GF_M2TS_TABLE_ID_NIT_ACTUAL:
            case GF_M2TS_TABLE_ID_TDT:
            case GF_M2TS_TABLE_ID_TOT:
            {
                GF_M2TS_SL_PCK pck;
                pck.data_len = sec->length;
                pck.data = sec->section;
                pck.stream = (GF_M2TS_ES *)ses;
                ts->on_event(ts, GF_M2TS_EVT_DVB_GENERAL, &pck);
            }
            }
        }

        has_syntax_indicator = (data[1] & 0x80) ? 1 : 0;
        if (has_syntax_indicator) {
            if (sec->length < 5) {
                GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER, ("[MPEG-2 TS] M2TS Table parsing error, length %d is too small\n", sec->length));
                return;
            }
            extended_table_id = (data[3] << 8) | data[4];
        } else {
            extended_table_id = 0;
        }

        prev_t = NULL;
        t = sec->table;
        while (t) {
            if ((t->table_id == table_id) && (t->ex_table_id == extended_table_id)) break;
            prev_t = t;
            t = t->next;
        }

        /*create table*/
        if (!t) {
            GF_SAFEALLOC(t, GF_M2TS_Table);
            if (!t) {
                GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER, ("[MPEG-2 TS] Fail to alloc table %d %d\n", table_id, extended_table_id));
                return;
            }
            GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER, ("[MPEG-2 TS] Creating table %d %d\n", table_id, extended_table_id));
            t->table_id = table_id;
            t->ex_table_id = extended_table_id;
            t->last_version_number = 0xFF;
            t->sections = gf_list_new();
            if (prev_t) prev_t->next = t;
            else sec->table = t;
        }

        if (has_syntax_indicator) {
            if (sec->length < 4) {
                GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER, ("[MPEG-2 TS] corrupted section length %d less than CRC \n", sec->length));
            } else {
                /*remove crc32*/
                sec->length -= 4;
                if (gf_m2ts_crc32_check((char *)data, sec->length)) {
                    s32 cur_sec_num;
                    t->version_number = (data[5] >> 1) & 0x1f;
                    if (t->last_section_number && t->section_number && (t->version_number != t->last_version_number)) {
                        GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER, ("[MPEG-2 TS] table transmission interrupted: previous table (v=%d) %d/%d sections - new table (v=%d) %d/%d sections\n", t->last_version_number, t->section_number, t->last_section_number, t->version_number, data[6] + 1, data[7] + 1));
                        gf_m2ts_reset_sections(t->sections);
                        t->section_number = 0;
                    }

                    t->current_next_indicator = (data[5] & 0x1) ? 1 : 0;
                    /*add one to section numbers to detect if we missed or not the first section in the table*/
                    cur_sec_num = data[6] + 1;
                    t->last_section_number = data[7] + 1;
                    section_start = 8;
                    /*we missed something*/
                    if (!sec->process_individual && t->section_number + 1 != cur_sec_num) {
                        /* TODO - Check how to handle sections when the first complete section does
                           not have its sec num 0 */
                        section_valid = 0;
                        if (t->is_init) {
                            GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER, ("[MPEG-2 TS] corrupted table (lost section %d)\n", cur_sec_num ? cur_sec_num - 1 : 31));
                        }
                    } else {
                        section_valid = 1;
                        t->section_number = cur_sec_num;
                    }
                } else {
                    GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER, ("[MPEG-2 TS] corrupted section (CRC32 failed)\n"));
                }
            }
        } else {
            section_valid = 1;
            section_start = 3;
        }
        /*process section*/
        if (section_valid) {
            GF_M2TS_Section *section;

            GF_SAFEALLOC(section, GF_M2TS_Section);
            if (!section) {
                GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER, ("[MPEG-2 TS] Fail to create section\n"));
                return;
            }
            section->data_size = sec->length - section_start;
            section->data = (unsigned char*)gf_malloc(sizeof(unsigned char) * section->data_size);
            memcpy(section->data, sec->section + section_start, sizeof(unsigned char) * section->data_size);
            gf_list_add(t->sections, section);

            if (t->section_number == 1) {
                status |= GF_M2TS_TABLE_START;
                if (t->last_version_number == t->version_number) {
                    t->is_repeat = 1;
                } else {
                    t->is_repeat = 0;
                }
                /*only update version number in the first section of the table*/
                t->last_version_number = t->version_number;
            }

            if (t->is_init) {
                if (t->is_repeat) {
                    status |= GF_M2TS_TABLE_REPEAT;
                } else {
                    status |= GF_M2TS_TABLE_UPDATE;
                }
            } else {
                status |= GF_M2TS_TABLE_FOUND;
            }

            if (t->last_section_number == t->section_number) {
                u32 table_size;

                status |= GF_M2TS_TABLE_END;

                table_size = 0;
                for (i = 0; i < gf_list_count(t->sections); i++) {
                    GF_M2TS_Section *a_sec = gf_list_get(t->sections, i);
                    table_size += a_sec->data_size;
                }
                if (t->is_repeat) {
                    if (t->table_size != table_size) {
                        status |= GF_M2TS_TABLE_UPDATE;
                        GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER, ("[MPEG-2 TS] Repeated section found with different sizes (old table %d bytes, new table %d bytes)\n", t->table_size, table_size));

                        t->table_size = table_size;
                    }
                } else {
                    t->table_size = table_