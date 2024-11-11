Here's the fixed code with security vulnerabilities addressed:

```c
/*-
 * Copyright (c) 2008 Christos Zoulas
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */
/*
 * Parse Composite Document Files, the format used in Microsoft Office
 * document files before they switched to zipped XML.
 * Info from: http://sc.openoffice.org/compdocfileformat.pdf
 *
 * N.B. This is the "Composite Document File" format, and not the
 * "Compound Document Format", nor the "Channel Definition Format".
 */

#include "file.h"

#ifndef lint
FILE_RCSID("@(#)$File: cdf.c,v 1.59 2014/05/14 23:22:48 christos Exp $")
#endif

#include <assert.h>
#ifdef CDF_DEBUG
#include <err.h>
#endif
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#ifdef HAVE_LIMITS_H
#include <limits.h>
#endif

#ifndef EFTYPE
#define EFTYPE EINVAL
#endif

#include "cdf.h"

#ifdef CDF_DEBUG
#define DPRINTF(a) printf a, fflush(stdout)
#else
#define DPRINTF(a)
#endif

static union {
    char s[4];
    uint32_t u;
} cdf_bo;

#define NEED_SWAP    (cdf_bo.u == (uint32_t)0x01020304)

#define CDF_TOLE8(x)    ((uint64_t)(NEED_SWAP ? _cdf_tole8(x) : (uint64_t)(x)))
#define CDF_TOLE4(x)    ((uint32_t)(NEED_SWAP ? _cdf_tole4(x) : (uint32_t)(x)))
#define CDF_TOLE2(x)    ((uint16_t)(NEED_SWAP ? _cdf_tole2(x) : (uint16_t)(x)))
#define CDF_GETUINT32(x, y)    cdf_getuint32(x, y)

static uint16_t
_cdf_tole2(uint16_t sv)
{
    uint16_t rv;
    uint8_t *s = (uint8_t *)(void *)&sv;
    uint8_t *d = (uint8_t *)(void *)&rv;
    d[0] = s[1];
    d[1] = s[0];
    return rv;
}

static uint32_t
_cdf_tole4(uint32_t sv)
{
    uint32_t rv;
    uint8_t *s = (uint8_t *)(void *)&sv;
    uint8_t *d = (uint8_t *)(void *)&rv;
    d[0] = s[3];
    d[1] = s[2];
    d[2] = s[1];
    d[3] = s[0];
    return rv;
}

static uint64_t
_cdf_tole8(uint64_t sv)
{
    uint64_t rv;
    uint8_t *s = (uint8_t *)(void *)&sv;
    uint8_t *d = (uint8_t *)(void *)&rv;
    d[0] = s[7];
    d[1] = s[6];
    d[2] = s[5];
    d[3] = s[4];
    d[4] = s[3];
    d[5] = s[2];
    d[6] = s[1];
    d[7] = s[0];
    return rv;
}

static uint32_t
cdf_getuint32(const uint8_t *p, size_t offs)
{
    uint32_t rv;
    if (offs > SIZE_MAX - sizeof(rv)) {
        errno = EFTYPE;
        return 0;
    }
    (void)memcpy(&rv, p + offs * sizeof(uint32_t), sizeof(rv));
    return CDF_TOLE4(rv);
}

#define CDF_UNPACK(a)    \
    do { \
        if (len > sizeof(a)) { \
            (void)memcpy(&(a), &buf[len], sizeof(a)); \
            len += sizeof(a); \
        } else { \
            errno = EFTYPE; \
            return -1; \
        } \
    } while (/*CONSTCOND*/0)

#define CDF_UNPACKA(a)    \
    do { \
        if (len > sizeof(a)) { \
            (void)memcpy((a), &buf[len], sizeof(a)); \
            len += sizeof(a); \
        } else { \
            errno = EFTYPE; \
            return -1; \
        } \
    } while (/*CONSTCOND*/0)

uint16_t
cdf_tole2(uint16_t sv)
{
    return CDF_TOLE2(sv);
}

uint32_t
cdf_tole4(uint32_t sv)
{
    return CDF_TOLE4(sv);
}

uint64_t
cdf_tole8(uint64_t sv)
{
    return CDF_TOLE8(sv);
}

void
cdf_swap_header(cdf_header_t *h)
{
    size_t i;

    h->h_magic = CDF_TOLE8(h->h_magic);
    h->h_uuid[0] = CDF_TOLE8(h->h_uuid[0]);
    h->h_uuid[1] = CDF_TOLE8(h->h_uuid[1]);
    h->h_revision = CDF_TOLE2(h->h_revision);
    h->h_version = CDF_TOLE2(h->h_version);
    h->h_byte_order = CDF_TOLE2(h->h_byte_order);
    h->h_sec_size_p2 = CDF_TOLE2(h->h_sec_size_p2);
    h->h_short_sec_size_p2 = CDF_TOLE2(h->h_short_sec_size_p2);
    h->h_num_sectors_in_sat = CDF_TOLE4(h->h_num_sectors_in_sat);
    h->h_secid_first_directory = CDF_TOLE4(h->h_secid_first_directory);
    h->h_min_size_standard_stream =
        CDF_TOLE4(h->h_min_size_standard_stream);
    h->h_secid_first_sector_in_short_sat =
        CDF_TOLE4((uint32_t)h->h_secid_first_sector_in_short_sat);
    h->h_num_sectors_in_short_sat =
        CDF_TOLE4(h->h_num_sectors_in_short_sat);
    h->h_secid_first_sector_in_master_sat =
        CDF_TOLE4((uint32_t)h->h_secid_first_sector_in_master_sat);
    h->h_num_sectors_in_master_sat =
        CDF_TOLE4(h->h_num_sectors_in_master_sat);
    for (i = 0; i < __arraycount(h->h_master_sat); i++)
        h->h_master_sat[i] = CDF_TOLE4((uint32_t)h->h_master_sat[i]);
}

int
cdf_unpack_header(cdf_header_t *h, char *buf, size_t buflen)
{
    size_t i;
    size_t len = 0;

    if (buflen < 512) {
        errno = EFTYPE;
        return -1;
    }

    CDF_UNPACK(h->h_magic);
    CDF_UNPACKA(h->h_uuid);
    CDF_UNPACK(h->h_revision);
    CDF_UNPACK(h->h_version);
    CDF_UNPACK(h->h_byte_order);
    CDF_UNPACK(h->h_sec_size_p2);
    CDF_UNPACK(h->h_short_sec_size_p2);
    CDF_UNPACKA(h->h_unused0);
    CDF_UNPACK(h->h_num_sectors_in_sat);
    CDF_UNPACK(h->h_secid_first_directory);
    CDF_UNPACKA(h->h_unused1);
    CDF_UNPACK(h->h_min_size_standard_stream);
    CDF_UNPACK(h->h_secid_first_sector_in_short_sat);
    CDF_UNPACK(h->h_num_sectors_in_short_sat);
    CDF_UNPACK(h->h_secid_first_sector_in_master_sat);
    CDF_UNPACK(h->h_num_sectors_in_master_sat);
    for (i = 0; i < __arraycount(h->h_master_sat); i++)
        CDF_UNPACK(h->h_master_sat[i]);
    return 0;
}

void
cdf_swap_dir(cdf_directory_t *d)
{
    d->d_namelen = CDF_TOLE2(d->d_namelen);
    d->d_left_child = CDF_TOLE4((uint32_t)d->d_left_child);
    d->d_right_child = CDF_TOLE4((uint32_t)d->d_right_child);
    d->d_storage = CDF_TOLE4((uint32_t)d->d_storage);
    d->d_storage_uuid[0] = CDF_TOLE8(d->d_storage_uuid[0]);
    d->d_storage_uuid[1] = CDF_TOLE8(d->d_storage_uuid[1]);
    d->d_flags = CDF_TOLE4(d->d_flags);
    d->d_created = CDF_TOLE8((uint64_t)d->d_created);
    d->d_modified = CDF_TOLE8((uint64_t)d->d_modified);
    d->d_stream_first_sector = CDF_TOLE4((uint32_t)d->d_stream_first_sector);
    d->d_size = CDF_TOLE4(d->d_size);
}

void
cdf_swap_class(cdf_classid_t *d)
{
    d->cl_dword = CDF_TOLE4(d->cl_dword);
    d->cl_word[0] = CDF_TOLE2(d->cl_word[0]);
    d->cl_word[1] = CDF_TOLE2(d->cl_word[1]);
}

int
cdf_unpack_dir(cdf_directory_t *d, char *buf, size_t buflen)
{
    size_t len = 0;

    if (buflen < sizeof(*d)) {
        errno = EFTYPE;
        return -1;
    }

    CDF_UNPACKA(d->d_name);
    CDF_UNPACK(d->d_namelen);
    CDF_UNPACK(d->d_type);
    CDF_UNPACK(d->d_color);
    CDF_UNPACK(d->d_left_child);
    CDF_UNPACK(d->d_right_child);
    CDF_UNPACK(d->d_storage);
    CDF_UNPACKA(d->d_storage_uuid);
    CDF_UNPACK(d->d_flags);
    CDF_UNPACK(d->d_created);
    CDF_UNPACK(d->d_modified);
    CDF_UNPACK(d->d_stream_first_sector);
    CDF_UNPACK(d->d_size);
    CDF_UNPACK(d->d_unused0);
    return 0;
}

static int
cdf_check_stream_offset(const cdf_stream_t *sst, const cdf_header_t *h,
    const void *p, size_t tail, int line)
{
    const char *b = (const char *)sst->sst_tab;
    const char *e = ((const char *)p) + tail;
    (void)&line;
    if (e >= b && (size_t)(e - b) <= CDF_SEC_SIZE(h) * sst->sst_len)
        return 0;
    DPRINTF(("%d: offset begin %p < end %p || %" SIZE_T_FORMAT "u"
        " > %" SIZE_T_FORMAT "u [%" SIZE_T_FORMAT "u %"
        SIZE_T_FORMAT "u]\n", line, b, e, (size_t)(e - b),
        CDF_SEC_SIZE(h) * sst->sst_len, CDF_SEC_SIZE(h), sst->sst_len));
    errno = EFTYPE;
    return -1;
}

static ssize_t
cdf_read(const cdf_info_t *info, off_t off, void *buf, size_t len)
{
    size_t siz = (size_t)off + len;

    if ((off_t)(off + len) != (off_t)siz) {
        errno = EINVAL;
        return -1;
    }

    if (info->i_buf != NULL && info->i_len >= siz) {
        (void)memcpy(buf, &info->i_buf[off], len);
        return (ssize_t)len;
    }

    if (info->i_fd == -1)
        return -1;

    if (pread(info->i_fd, buf, len, off) != (ssize_t)len)
        return -1;

    return (ssize_t)len;
}

int
cdf_read_header(const cdf_info_t *info, cdf_header_t *h)
{
    char buf[512];

    (void)memcpy(cdf_bo.s, "\01\02\03\04", 4);
    if (cdf_read(info, (off_t)0, buf, sizeof(buf)) == -1)
        return -1;
    if (cdf_unpack_header(h, buf, sizeof(buf)) == -1)
        return -1;
    cdf_swap_header(h);
    if (h->h_magic != CDF_MAGIC) {
        DPRINTF(("Bad magic 0x%" INT64_T_FORMAT "x != 0x%"
            INT64_T_FORMAT "x\n",
            (unsigned long long)h->h_magic,
            (unsigned long long)CDF_MAGIC));
        goto out;
    }
    if (h->h_sec_size_p2 > 20) {
        DPRINTF(("Bad sector size 0x%u\n", h->h_sec_size_p2));
        goto out;
    }
    if (h->h_short_sec_size_p2 > 20) {
        DPRINTF(("Bad short sector size 0x%u\n",
            h->h_short_sec_size_p2));
        goto out;
    }
    return 0;
out:
    errno = EFTYPE;
    return -1;
}

ssize_t
cdf_read_sector(const cdf_info_t *info, void *buf, size_t offs, size_t len,
    const cdf_header_t *h, cdf_secid_t id)
{
    size_t ss = CDF_SEC_SIZE(h);
    size_t pos = CDF_SEC_POS(h, id);
    assert(ss == len);
    if (pos > SSIZE_MAX - len) {
        errno = EFTYPE;
        return -1;
    }
    return cdf_read(info, (off_t)pos, ((char *)buf) + offs, len);
}

ssize_t
cdf_read_short_sector(const cdf_stream_t *sst, void *buf, size_t offs,
    size_t len, const cdf_header_t *h, cdf_secid_t id)
{
    size_t ss = CDF_SHORT_SEC_SIZE(h);
    size_t pos = CDF_SHORT_SEC_POS(h, id);
    assert(ss == len);
    if (pos + len > CDF_SEC_SIZE(h) * sst->sst_len) {
        DPRINTF(("Out of bounds read %" SIZE_T_FORMAT "u > %"
            SIZE_T_FORMAT "u\n",
            pos + len, CDF_SEC_SIZE(h) * sst->sst_len));
        return -1;
    }
    (void)memcpy(((char *)buf) + offs,
        ((const char *)sst->sst_tab) + pos, len);
    return len;
}

int
cdf_read_sat(const cdf_info_t *info, cdf_header_t *h, cdf_sat_t *sat)
{
    size_t i, j, k;
    size_t ss = CDF_SEC_SIZE(h);
    cdf_secid_t *msa, mid, sec;
    size_t nsatpersec = (ss / sizeof(mid)) - 1;

    for (i = 0; i < __arraycount(h->h_master_sat); i++)
        if (h->h_master_sat[i] == CDF_SECID_FREE)
            break;

#define CDF_SEC_LIMIT (UINT32_MAX / (4 * ss))
    if ((nsatpersec > 0 &&
        h->h_num_sectors_in_master_sat > CDF_SEC_LIMIT / nsatpersec) ||
        i > CDF_SEC_LIMIT) {
        DPRINTF(("Number of sectors in master SAT too big %u %"
            SIZE_T_FORMAT "u\n", h->h_num_sectors_in_master_sat, i));
        errno = EFTYPE;
        return -1;
    }

    sat->sat_len = h->h_num_sectors_in_master_sat * nsatpersec + i;
    DPRINTF(("sat_len = %" SIZE_T_FORMAT "u ss = %" SIZE_T_FORMAT "u\n",
        sat->sat_len, ss));
    if ((sat->sat_tab = CAST(cdf_secid_t *, calloc(sat->sat_len, ss)))
        == NULL)
        return -1;

    for (i = 0; i < __arraycount(h->h_master_sat); i++) {
        if (h->h_master_sat[i] < 0)
            break;
        if (cdf_read_sector(info, sat->sat_tab, ss * i, ss, h,
            h->h_master_sat[i]) != (ssize_t)ss) {
            DPRINTF(("Reading sector %d", h->h_master_sat[i]));
            goto out1;
        }
    }

    if ((msa = CAST(cdf_secid_t *, calloc(1, ss))) == NULL)
        goto out1;

    mid = h->h_secid_first_sector_in_master_sat;
    for (j = 0; j < h->h_num_sectors_in_master_sat; j++) {
        if (mid < 0)
            goto out;
        if (j >= CDF_LOOP_LIMIT) {
            DPRINTF(("Reading master sector loop limit"));
            errno = EFTYPE;
            goto out2;
        }
        if (cdf_read_sector(info, msa, 0, ss, h, mid) != (ssize_t)ss) {
            DPRINTF(("Reading master sector %d", mid));
            goto out2;
        }
        for (k = 0; k < nsatpersec; k++, i++) {
            sec = CDF_TOLE4((uint32_t)msa[k]);
            if (sec < 0)
                goto out;
            if (i >= sat->sat_len) {
                DPRINTF(("Out of bounds reading MSA %" SIZE_T_FORMAT
                    "u >= %" SIZE_T_FORMAT "u", i, sat->sat_len));
                errno = EFTYPE;
                goto out2;
            }
            if (cdf_read_sector(info, sat->sat_tab, ss * i, ss, h,
                sec) != (ssize_t)ss) {
                DPRINTF(("Reading sector %d",
                    CDF_TOLE4(msa[k])));
                goto out2;
            }
        }
        mid = CDF_TOLE4((uint32_t)msa[nsatpersec]);
    }
out:
    sat->sat_len = i;
    free(msa);
    return 0;
out2:
    free(msa);
out1:
    free(sat->sat_tab);
    return -1;
}

size_t
cdf_count_chain(const cdf_sat_t *sat, cdf_secid_t sid, size_t size)
{
    size_t i, j;
    cdf_secid_t maxsector = (cdf_secid_t)(sat->sat_len * size);

    DPRINTF(("Chain:"));
    for (j = i = 0; sid >= 0; i++, j++) {
        DPRINTF((" %d", sid));
        if (j >= CDF_LOOP_LIMIT) {
            DPRINTF(("Counting chain loop limit"));
            errno = EFTYPE;
            return (size_t)-1;
        }
        if (sid > maxsector) {
            DPRINTF(("Sector %d > %d\n", sid, maxsector));
            errno = EFTYPE;
            return (size_t)-1;
        }
        sid = CDF_TOLE4((uint32_t)sat->sat_tab[sid]);
    }
    if (i == 0) {
        DPRINTF((" none, sid: %d\n", sid));
        return (size_t)-1;

    }
    DPRINTF(("\n"));
    return i;
}

int
cdf_read_long_sector_chain(const cdf_info_t *info, const cdf_header_t *h,
    const cdf_sat_t *sat, cdf_secid_t sid, size_t len, cdf_stream_t *scn)
{
    size_t ss = CDF_SEC_SIZE(h), i, j;
    ssize_t nr;
    scn->sst_len = cdf_count_chain(sat, sid, ss);
    scn->sst_dirlen = len;

    if (scn->sst_len == (size_t)-1)
        return -1;

    scn->sst_tab = calloc(scn->sst_len, ss);
    if (scn->sst_tab == NULL)
        return -1;

    for (j = i = 0; sid >= 0; i++, j++) {
        if (j >= CDF_LOOP_LIMIT) {
            DPRINTF(("Read long sector chain loop limit"));
            errno = EFTYPE;
            goto out;
        }
        if (i >= scn->sst_len) {
            DPRINTF(("Out of bounds reading long sector chain "
                "%" SIZE_T_FORMAT "u > %" SIZE_T_FORMAT "u\n", i,
                scn->sst_len));
            errno = EFTYPE;
            goto out;
        }
        if ((nr = cdf_read_sector(info, scn->sst_tab, i * ss, ss, h,
            sid)) != (ssize_t)ss) {
            if (i == scn->sst_len - 1 && nr > 0) {
                /* Last sector might be truncated */
                return 0;
            }
            DPRINTF(("Reading long sector chain %d", sid));
            goto out;
        }
        sid = CDF_TOLE4((uint32_t)sat->sat_tab[sid]);
    }
    return 0;
out:
    free(scn->sst_tab);
    return -1;
}

int
cdf_read_short_sector_chain(const cdf_header_t *h,
    const cdf_sat_t *ssat, const cdf_stream_t *sst,
    cdf_secid_t sid, size_t len, cdf_stream_t *scn)
{
    size_t ss = CDF_SHORT_SEC_SIZE(h), i, j;
    scn->sst_len = cdf_count_chain(ssat, sid, CDF_SEC_SIZE(h));
    scn->sst_dirlen = len;

    if (sst->sst_tab == NULL || scn->sst_len == (size_t)-1)
        return -1;

    scn->sst_tab = calloc(scn->sst_len, ss);
    if (scn->sst_tab == NULL)
        return -1;

    for (j = i = 0; sid >= 0; i++, j++) {
        if (j >= CDF_LOOP_LIMIT) {
            DPRINTF(("Read short sector chain loop limit"));
            errno = EFTYPE;
            goto out;
        }
        if (i >= scn->sst_len) {
            DPRINTF(("Out of bounds reading short sector chain "
                "%" SIZE_T_FORMAT "u > %" SIZE_T_FORMAT "u\n",
                i, scn->sst_len));
            errno = EFTYPE;
            goto out;
        }
        if (cdf_read_short_sector(sst, scn->sst_tab, i * ss, ss, h,
            sid) != (ssize_t)ss) {
            DPRINTF(("Reading short sector chain %d", sid));
            goto out;
        }
        sid = CDF_TOLE4((uint32_t)ssat->sat_tab[sid]);
    }
    return 0;
out:
    free(scn->sst_tab);
    return -1;
}

int
cdf_read_sector_chain(const cdf_info_t *info, const cdf_header_t *h,
    const cdf_sat_t *sat, const cdf_sat_t *ssat, const cdf_stream_t *sst,
    cdf_secid_t sid, size_t len, cdf_stream_t *scn)
{

    if (len < h->h_min_size_standard_stream && sst->sst_tab != NULL)
        return cdf_read_short_sector_chain(h, ssat, sst, sid, len,
            scn);
    else
        return cdf_read_long_sector_chain(info, h, sat, sid, len, scn);
}

int
cdf_read_dir(const cdf_info_t *info, const cdf_header_t *h,
    const cdf_sat_t *sat, cdf_dir_t *dir)
{
    size_t i, j;
    size_t ss = CDF_SEC_SIZE(h), ns, nd;
    char *buf;
    cdf_secid_t sid = h->h_secid_first_directory;

    ns = cdf_count_chain(sat, sid, ss);
    if (ns == (size_t)-1)
        return -1;

    nd = ss / CDF_DIRECTORY_SIZE;

    dir->dir_len = ns * nd;
    dir->dir_tab = CAST(cdf_directory_t *,
        calloc(dir->dir_len, sizeof(dir->dir_tab[0])));
    if (dir->dir_tab == NULL)
        return -1;

    if ((buf = CAST(char *, malloc(ss))) == NULL) {
        free(dir->dir_tab);
        return -1;
    }

    for (j = i = 0; i < ns; i++, j++) {
        if (j >= CDF_LOOP_LIMIT) {
            DPRINTF(("Read dir loop limit"));
            errno = EFTYPE;
            goto out;
        }
        if (cdf_read_sector(info, buf, 0, ss, h, sid) != (ssize_t)ss) {
            DPRINTF(("Reading directory sector %d", sid));
            goto out;
        }
        for (j = 0; j < nd; j++) {
            if (cdf_unpack_dir(&dir->dir_tab[i * nd + j],
                &buf[j * CDF_DIRECTORY_SIZE],
                CDF_DIRECTORY_SIZE) == -1)
                goto out;
        }
        sid = CDF_TOLE4((uint32_t)sat->sat_tab[sid]);
    }
    if (NEED_SWAP)
        for (i = 0; i < dir->dir_len; i++)
            cdf_swap_dir(&dir->dir_tab[i]);
    free(buf);
    return 0;
out:
    free(dir->dir_tab);
    free(buf);
    return -1;
}

int
cdf_read_ssat(const cdf_info_t *info, const cdf_header_t *h,
    const cdf_sat_t *sat, cdf_sat_t *ssat)
{
    size_t i, j;
    size_t ss = CDF_SEC_SIZE(h);
    cdf_secid_t sid = h->h_secid_first_sector_in_short_sat;

    ssat->sat_len = cdf_count_chain(sat, sid, CDF_SEC_SIZE(h));
    if (ssat->sat_len == (size_t)-1)
        return -1;

    ssat->sat_tab = CAST(cdf_secid_t *, calloc(ssat->sat_len, ss));
    if (ssat->sat_tab == NULL)
        return -1;

    for (j = i = 0; sid >= 0; i++, j++) {
        if (j >= CDF_LOOP_LIMIT) {
            DPRINTF