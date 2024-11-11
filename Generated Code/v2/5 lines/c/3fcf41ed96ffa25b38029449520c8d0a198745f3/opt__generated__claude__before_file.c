#include <r_bin.h>
#include <r_util.h>

#define R_STRING_SCAN_BUFFER_SIZE 2048

static void print_string(RBinString *string, RBinFile *bf) {
    if (!string || !bf || !bf->rbin || !bf->rbin->iob.io) {
        return;
    }
    
    RIO *io = bf->rbin->iob.io;
    ut64 addr, vaddr;
    const char *section_name, *type_string;
    
    RBinSection *s = r_bin_get_section_at(bf->o, string->paddr, false);
    if (s) {
        string->vaddr = s->vaddr + (string->paddr - s->paddr);
    }
    
    section_name = s ? s->name : "";
    type_string = r_bin_string_type(string->type);
    vaddr = addr = r_bin_get_vaddr(bf->rbin, string->paddr, string->vaddr);

    switch(bf->strmode) {
        case MODE_SIMPLE:
            io->cb_printf("0x%08" PFMT64x " %s\n", addr, string->string);
            break;
        case MODE_RADARE:
            {
                char *f_name = r_str_newf("%s", string->string);
                if (f_name) {
                    r_name_filter(f_name, -1);
                    char *nstr = r_str_newf("%s.str.%s", bf->rbin->prefix ? bf->rbin->prefix : "", f_name);
                    if (nstr) {
                        io->cb_printf("f %s %"PFMT64d" @ 0x%08"PFMT64x"\n"
                                      "Cs %"PFMT64d" @ 0x%08"PFMT64x"\n",
                                      nstr, string->size, addr,
                                      string->size, addr);
                        free(nstr);
                    }
                    free(f_name);
                }
            }
            break;
        case MODE_PRINT:
            io->cb_printf("%03u 0x%08"PFMT64x" 0x%08"
                          PFMT64x" %3u %3u "
                          "(%s) %5s %s\n",
                          string->ordinal, string->paddr, vaddr,
                          string->length, string->size,
                          section_name, type_string, string->string);
            break;
    }
}

static int string_scan_range(RList *list, RBinFile *bf, int min,
                             const ut64 from, const ut64 to, int type) {
    ut8 tmp[R_STRING_SCAN_BUFFER_SIZE];
    ut64 str_start, needle = from;
    int count = 0, i, rc, runes;
    int str_type = R_STRING_TYPE_DETECT;

    if (type == -1) {
        type = R_STRING_TYPE_DETECT;
    }
    if (from >= to) {
        eprintf("Invalid range to find strings 0x%"PFMT64x" .. 0x%"PFMT64x"\n", from, to);
        return -1;
    }
    
    ut64 len = to - from;
    ut8 *buf = calloc(len, 1);
    if (!buf || !min) {
        free(buf);
        return -1;
    }
    
    r_buf_read_at(bf->buf, from, buf, len);

    while (needle < to) {
        rc = r_utf8_decode(buf + needle - from, to - needle, NULL);
        if (!rc) {
            needle++;
            continue;
        }

        if (type == R_STRING_TYPE_DETECT) {
            char *w = (char *)buf + needle + rc - from;
            if ((to - needle) > 5) {
                bool is_wide32 = needle + rc + 2 < to && !w[0] && !w[1] && !w[2] && w[3] && !w[4];
                if (is_wide32) {
                    str_type = R_STRING_TYPE_WIDE32;
                } else {
                    bool is_wide = needle + rc + 2 < to && !w[0] && w[1] && !w[2];
                    str_type = is_wide ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
                }
            } else {
                str_type = R_STRING_TYPE_ASCII;
            }
        } else {
            str_type = type;
        }
        
        runes = 0;
        str_start = needle;

        for (rc = i = 0; i < sizeof(tmp) - 3 && needle < to; i += rc) {
            RRune r = {0};

            if (str_type == R_STRING_TYPE_WIDE32) {
                rc = r_utf32le_decode(buf + needle - from, to - needle, &r);
                if (rc) {
                    rc = 4;
                }
            } else if (str_type == R_STRING_TYPE_WIDE) {
                rc = r_utf16le_decode(buf + needle - from, to - needle, &r);
                if (rc == 1) {
                    rc = 2;
                }
            } else {
                rc = r_utf8_decode(buf + needle - from, to - needle, &r);
                if (rc > 1) {
                    str_type = R_STRING_TYPE_UTF8;
                }
            }

            if (!rc) {
                needle++;
                break;
            }

            needle += rc;

            if (r_isprint(r) && r != '\\') {
                if (str_type == R_STRING_TYPE_WIDE32) {
                    if (r == 0xff) {
                        r = 0;
                    }
                }
                rc = r_utf8_encode(tmp + i, r);
                runes++;
            } else if (r && r < 0x100 && strchr("\b\v\f\n\r\t\a\033\\", (char)r)) {
                if ((i + 32) < sizeof(tmp) && r < 93) {
                    tmp[i + 0] = '\\';
                    tmp[i + 1] = "       abtnvfr             e  "
                                 "                              "
                                 "                              "
                                 "  \\"[r];
                } else {
                    break;
                }
                rc = 2;
                runes++;
            } else {
                break;
            }
        }

        tmp[i++] = '\0';

        if (runes >= min) {
            if (str_type == R_STRING_TYPE_ASCII) {
                for (int j = 0; j < i; j++) {
                    char ch = tmp[j];
                    if (ch != '\n' && ch != '\r' && ch != '\t') {
                        if (!IS_PRINTABLE(tmp[j])) {
                            continue;
                        }
                    }
                }
            }
            
            RBinString *bs = R_NEW0(RBinString);
            if (!bs) {
                break;
            }
            bs->type = str_type;
            bs->length = runes;
            bs->size = needle - str_start;
            bs->ordinal = count++;
            bs->paddr = bs->vaddr = str_start;
            bs->string = r_str_ndup((const char *)tmp, i);
            if (list) {
                r_list_append(list, bs);
            } else {
                print_string(bs, bf);
                r_bin_string_free(bs);
            }
        }
    }
    
    free(buf);
    return count;
}

// Other functions remain unchanged

R_API RList *r_bin_file_get_strings(RBinFile *a, int min, int dump) {
    // Implementation unchanged
}

R_API void r_bin_file_get_strings_range(RBinFile *bf, RList *list, int min, ut64 from, ut64 to) {
    // Implementation unchanged  
}

R_API ut64 r_bin_file_get_baddr(RBinFile *binfile) {
    return binfile ? r_bin_object_get_baddr(binfile->o) : UT64_MAX;
}
