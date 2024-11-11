Here's the fixed code with security vulnerabilities addressed:

```c
#include <assert.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <time.h>
#include <stdint.h>
#include <limits.h>
#if defined(HAVE_LOCALE_H)
#include <locale.h>
#endif

#define OFFSET_OOB(n, o, i) ((n) < (o) || (i) > ((n) - (o)))

protected int
file_softmagic(struct magic_set *ms, const unsigned char *buf, size_t nbytes,
    size_t level, int mode, int text)
{
    struct mlist *ml;
    int rv, printed_something = 0, need_separator = 0;
    for (ml = ms->mlist[0]->next; ml != ms->mlist[0]; ml = ml->next) {
        if ((rv = match(ms, ml->magic, ml->nmagic, buf, nbytes, 0, mode,
            text, 0, level, &printed_something, &need_separator,
            NULL)) != 0)
            return rv;
    }
    return 0;
}

private int
match(struct magic_set *ms, struct magic *magic, uint32_t nmagic,
    const unsigned char *s, size_t nbytes, size_t offset, int mode, int text,
    int flip, int recursion_level, int *printed_something, int *need_separator,
    int *returnval)
{
    uint32_t magindex = 0;
    unsigned int cont_level = 0;
    int returnvalv = 0, e;
    int firstline = 1;
    int print = (ms->flags & (MAGIC_MIME|MAGIC_APPLE)) == 0;

    if (returnval == NULL)
        returnval = &returnvalv;

    if (recursion_level >= 20) {
        file_error(ms, 0, "recursion nesting exceeded");
        return -1;
    }

    for (magindex = 0; magindex < nmagic; magindex++) {
        int flush = 0;
        struct magic *m = &magic[magindex];

        if (m->type != FILE_NAME && ((IS_STRING(m->type) &&
            ((text && (m->str_flags & FLT) == STRING_BINTEST) ||
            (!text && (m->str_flags & FLT) == STRING_TEXTTEST))) ||
            (m->flag & mode) != mode)) {
            while (magindex + 1 < nmagic &&
                   magic[magindex + 1].cont_level != 0 &&
                   ++magindex)
                continue;
            continue;
        }

        ms->offset = m->offset;
        ms->line = m->lineno;

        switch (mget(ms, s, m, nbytes, offset, cont_level, mode, text,
            flip, recursion_level + 1, printed_something,
            need_separator, returnval)) {
        case -1:
            return -1;
        case 0:
            flush = m->reln != '!';
            break;
        default:
            if (m->type == FILE_INDIRECT)
                *returnval = 1;

            switch (magiccheck(ms, m)) {
            case -1:
                return -1;
            case 0:
                flush++;
                break;
            default:
                flush = 0;
                break;
            }
            break;
        }
        if (flush) {
            while (magindex < nmagic - 1 &&
                magic[magindex + 1].cont_level != 0)
                magindex++;
            continue;
        }

        if ((e = handle_annotation(ms, m)) != 0) {
            *need_separator = 1;
            *printed_something = 1;
            *returnval = 1;
            return e;
        }

        if (*m->desc) {
            *need_separator = 1;
            *printed_something = 1;
            if (print_sep(ms, firstline) == -1)
                return -1;
        }

        if (print && mprint(ms, m) == -1)
            return -1;

        ms->c.li[cont_level].off = moffset(ms, m);

        if (++cont_level >= ms->c.len) {
            size_t newlen = ms->c.len + 20;
            struct level_info *li = realloc(ms->c.li, 
                                            newlen * sizeof(*li));
            if (li == NULL) {
                file_oomem(ms, newlen * sizeof(*li));
                return -1;
            }
            ms->c.li = li;
            ms->c.len = newlen;
        }

        while (++magindex < nmagic && magic[magindex].cont_level != 0) {
            m = &magic[magindex];
            ms->line = m->lineno;

            if (cont_level < m->cont_level)
                continue;
            if (cont_level > m->cont_level) {
                cont_level = m->cont_level;
            }
            ms->offset = m->offset;
            if (m->flag & OFFADD) {
                ms->offset +=
                    ms->c.li[cont_level - 1].off;
            }

            switch (mget(ms, s, m, nbytes, offset, cont_level, mode,
                text, flip, recursion_level + 1, printed_something,
                need_separator, returnval)) {
            case -1:
                return -1;
            case 0:
                if (m->reln != '!')
                    continue;
                flush = 1;
                break;
            default:
                if (m->type == FILE_INDIRECT)
                    *returnval = 1;
                flush = 0;
                break;
            }

            switch (flush ? 1 : magiccheck(ms, m)) {
            case -1:
                return -1;
            case 0:
                break;
            default:
                if (m->type == FILE_CLEAR)
                    ms->c.li[cont_level].got_match = 0;
                else if (ms->c.li[cont_level].got_match) {
                    if (m->type == FILE_DEFAULT)
                        break;
                } else
                    ms->c.li[cont_level].got_match = 1;
                if ((e = handle_annotation(ms, m)) != 0) {
                    *need_separator = 1;
                    *printed_something = 1;
                    *returnval = 1;
                    return e;
                }
                if (*m->desc) {
                    if (!*printed_something) {
                        *printed_something = 1;
                        if (print_sep(ms, firstline) == -1)
                            return -1;
                    }
                }
                if (*need_separator
                    && ((m->flag & NOSPACE) == 0)
                    && *m->desc) {
                    if (print &&
                        file_printf(ms, " ") == -1)
                        return -1;
                    *need_separator = 0;
                }
                if (print && mprint(ms, m) == -1)
                    return -1;

                ms->c.li[cont_level].off = moffset(ms, m);

                if (*m->desc)
                    *need_separator = 1;

                if (++cont_level >= ms->c.len) {
                    size_t newlen = ms->c.len + 20;
                    struct level_info *li = realloc(ms->c.li, 
                                                    newlen * sizeof(*li));
                    if (li == NULL) {
                        file_oomem(ms, newlen * sizeof(*li));
                        return -1;
                    }
                    ms->c.li = li;
                    ms->c.len = newlen;
                }
                break;
            }
        }
        if (*printed_something) {
            firstline = 0;
            if (print)
                *returnval = 1;
        }
        if ((ms->flags & MAGIC_CONTINUE) == 0 && *printed_something) {
            return *returnval;
        }
    }
    return *returnval;
}

private int
mget(struct magic_set *ms, const unsigned char *s, struct magic *m,
    size_t nbytes, size_t o, unsigned int cont_level, int mode, int text,
    int flip, int recursion_level, int *printed_something,
    int *need_separator, int *returnval)
{
    uint32_t offset = ms->offset;
    uint32_t count = m->str_range;
    union VALUETYPE *p = &ms->ms_value;

    if (recursion_level >= 20) {
        file_error(ms, 0, "recursion nesting exceeded");
        return -1;
    }

    if (mcopy(ms, p, m->type, m->flag & INDIR, s, offset + o,
        nbytes, count) == -1)
        return -1;

    if (m->flag & INDIR) {
        int off = m->in_offset;
        if (m->in_op & FILE_OPINDIRECT) {
            const union VALUETYPE *q = (const union VALUETYPE *)(s + offset + off);
            switch (cvt_flip(m->in_type, flip)) {
            case FILE_BYTE:
                off = q->b;
                break;
            case FILE_SHORT:
                off = q->h;
                break;
            case FILE_BESHORT:
                off = (short)((q->hs[0]<<8)|(q->hs[1]));
                break;
            case FILE_LESHORT:
                off = (short)((q->hs[1]<<8)|(q->hs[0]));
                break;
            case FILE_LONG:
                off = q->l;
                break;
            case FILE_BELONG:
            case FILE_BEID3:
                off = (int32_t)((q->hl[0]<<24)|(q->hl[1]<<16)|
                         (q->hl[2]<<8)|(q->hl[3]));
                break;
            case FILE_LEID3:
            case FILE_LELONG:
                off = (int32_t)((q->hl[3]<<24)|(q->hl[2]<<16)|
                         (q->hl[1]<<8)|(q->hl[0]));
                break;
            case FILE_MELONG:
                off = (int32_t)((q->hl[1]<<24)|(q->hl[0]<<16)|
                         (q->hl[3]<<8)|(q->hl[2]));
                break;
            }
        }
        switch (cvt_flip(m->in_type, flip)) {
        case FILE_BYTE:
            if (OFFSET_OOB(nbytes, offset, 1))
                return 0;
            if (off) {
                switch (m->in_op & FILE_OPS_MASK) {
                case FILE_OPAND:
                    offset = p->b & off;
                    break;
                case FILE_OPOR:
                    offset = p->b | off;
                    break;
                case FILE_OPXOR:
                    offset = p->b ^ off;
                    break;
                case FILE_OPADD:
                    offset = p->b + off;
                    break;
                case FILE_OPMINUS:
                    offset = p->b - off;
                    break;
                case FILE_OPMULTIPLY:
                    offset = p->b * off;
                    break;
                case FILE_OPDIVIDE:
                    if (off == 0) {
                        file_error(ms, 0, "Division by zero");
                        return -1;
                    }
                    offset = p->b / off;
                    break;
                case FILE_OPMODULO:
                    if (off == 0) {
                        file_error(ms, 0, "Modulo by zero");
                        return -1;
                    }
                    offset = p->b % off;
                    break;
                }
            } else
                offset = p->b;
            if (m->in_op & FILE_OPINVERSE)
                offset = ~offset;
            break;
        case FILE_BESHORT:
            if (OFFSET_OOB(nbytes, offset, 2))
                return 0;
            if (off) {
                switch (m->in_op & FILE_OPS_MASK) {
                case FILE_OPAND:
                    offset = ((p->hs[0]<<8)|p->hs[1]) & off;
                    break;
                case FILE_OPOR:
                    offset = ((p->hs[0]<<8)|p->hs[1]) | off;
                    break;
                case FILE_OPXOR:
                    offset = ((p->hs[0]<<8)|p->hs[1]) ^ off;
                    break;
                case FILE_OPADD:
                    offset = ((p->hs[0]<<8)|p->hs[1]) + off;
                    break;
                case FILE_OPMINUS:
                    offset = ((p->hs[0]<<8)|p->hs[1]) - off;
                    break;
                case FILE_OPMULTIPLY:
                    offset = ((p->hs[0]<<8)|p->hs[1]) * off;
                    break;
                case FILE_OPDIVIDE:
                    if (off == 0) {
                        file_error(ms, 0, "Division by zero");
                        return -1;
                    }
                    offset = ((p->hs[0]<<8)|p->hs[1]) / off;
                    break;
                case FILE_OPMODULO:
                    if (off == 0) {
                        file_error(ms, 0, "Modulo by zero");
                        return -1;
                    }
                    offset = ((p->hs[0]<<8)|p->hs[1]) % off;
                    break;
                }
            } else
                offset = (p->hs[0]<<8)|p->hs[1];
            if (m->in_op & FILE_OPINVERSE)
                offset = ~offset;
            break;
        case FILE_LESHORT:
            if (OFFSET_OOB(nbytes, offset, 2))
                return 0;
            if (off) {
                switch (m->in_op & FILE_OPS_MASK) {
                case FILE_OPAND:
                    offset = ((p->hs[1]<<8)|p->hs[0]) & off;
                    break;
                case FILE_OPOR:
                    offset = ((p->hs[1]<<8)|p->hs[0]) | off;
                    break;
                case FILE_OPXOR:
                    offset = ((p->hs[1]<<8)|p->hs[0]) ^ off;
                    break;
                case FILE_OPADD:
                    offset = ((p->hs[1]<<8)|p->hs[0]) + off;
                    break;
                case FILE_OPMINUS:
                    offset = ((p->hs[1]<<8)|p->hs[0]) - off;
                    break;
                case FILE_OPMULTIPLY:
                    offset = ((p->hs[1]<<8)|p->hs[0]) * off;
                    break;
                case FILE_OPDIVIDE:
                    if (off == 0) {
                        file_error(ms, 0, "Division by zero");
                        return -1;
                    }
                    offset = ((p->hs[1]<<8)|p->hs[0]) / off;
                    break;
                case FILE_OPMODULO:
                    if (off == 0) {
                        file_error(ms, 0, "Modulo by zero");
                        return -1;
                    }
                    offset = ((p->hs[1]<<8)|p->hs[0]) % off;
                    break;
                }
            } else
                offset = (p->hs[1]<<8)|p->hs[0];
            if (m->in_op & FILE_OPINVERSE)
                offset = ~offset;
            break;
        case FILE_SHORT:
            if (OFFSET_OOB(nbytes, offset, 2))
                return 0;
            if (off) {
                switch (m->in_op & FILE_OPS_MASK) {
                case FILE_OPAND:
                    offset = p->h & off;
                    break;
                case FILE_OPOR:
                    offset = p->h | off;
                    break;
                case FILE_OPXOR:
                    offset = p->h ^ off;
                    break;
                case FILE_OPADD:
                    offset = p->h + off;
                    break;
                case FILE_OPMINUS:
                    offset = p->h - off;
                    break;
                case FILE_OPMULTIPLY:
                    offset = p->h * off;
                    break;
                case FILE_OPDIVIDE:
                    if (off == 0) {
                        file_error(ms, 0, "Division by zero");
                        return -1;
                    }
                    offset = p->h / off;
                    break;
                case FILE_OPMODULO:
                    if (off == 0) {
                        file_error(ms, 0, "Modulo by zero");
                        return -1;
                    }
                    offset = p->h % off;
                    break;
                }
            }
            else
                offset = p->h;
            if (m->in_op & FILE_OPINVERSE)
                offset = ~offset;
            break;
        case FILE_BELONG:
        case FILE_BEID3:
            if (OFFSET_OOB(nbytes, offset, 4))
                return 0;
            if (off) {
                switch (m->in_op & FILE_OPS_MASK) {
                case FILE_OPAND:
                    offset = ((p->hl[0]<<24)|(p->hl[1]<<16)|
                              (p->hl[2]<<8)|p->hl[3]) & off;
                    break;
                case FILE_OPOR:
                    offset = ((p->hl[0]<<24)|(p->hl[1]<<16)|
                              (p->hl[2]<<8)|p->hl[3]) | off;
                    break;
                case FILE_OPXOR:
                    offset = ((p->hl[0]<<24)|(p->hl[1]<<16)|
                              (p->hl[2]<<8)|p->hl[3]) ^ off;
                    break;
                case FILE_OPADD:
                    offset = ((p->hl[0]<<24)|(p->hl[1]<<16)|
                              (p->hl[2]<<8)|p->hl[3]) + off;
                    break;
                case FILE_OPMINUS:
                    offset = ((p->hl[0]<<24)|(p->hl[1]<<16)|
                              (p->hl[2]<<8)|p->hl[3]) - off;
                    break;
                case FILE_OPMULTIPLY:
                    offset = ((p->hl[0]<<24)|(p->hl[1]<<16)|
                              (p->hl[2]<<8)|p->hl[3]) * off;
                    break;
                case FILE_OPDIVIDE:
                    if (off == 0) {
                        file_error(ms, 0, "Division by zero");
                        return -1;
                    }
                    offset = ((p->hl[0]<<24)|(p->hl[1]<<16)|
                              (p->hl[2]<<8)|p->hl[3]) / off;
                    break;
                case FILE_OPMODULO:
                    if (off == 0) {
                        file_error(ms, 0, "Modulo by zero");
                        return -1;
                    }
                    offset = ((p->hl[0]<<24)|(p->hl[1]<<16)|
                              (p->hl[2]<<8)|p->hl[3]) % off;
                    break;
                }
            } else
                offset = (p->hl[0]<<24)|(p->hl[1]<<16)|
                         (p->hl[2]<<8)|p->hl[3];
            if (m->in_op & FILE_OPINVERSE)
                offset = ~offset;
            break;
        case FILE_LELONG:
        case FILE_LEID3:
            if (OFFSET_OOB(nbytes, offset, 4))
                return 0;
            if (off) {
                switch (m->in_op & FILE_OPS_MASK) {
                case FILE_OPAND:
                    offset = ((p->hl[3]<<24)|(p->hl[2]<<16)|
                              (p->hl[1]<<8)|p->hl[0]) & off;
                    break;
                case FILE_OPOR:
                    offset = ((p->hl[3]<<24)|(p->hl[2]<<16)|
                              (p->hl[1]<<8)|p->hl[0]) | off;
                    break;
                case FILE_OPXOR:
                    offset = ((p->hl[3]<<24)|(p->hl[2]<<16)|
                              (p->hl[1]<<8)|p->hl[0]) ^ off;
                    break;
                case FILE_OPADD:
                    offset = ((p->hl[3]<<24)|(p->hl[2]<<16)|
                              (p->hl[1]<<8)|p->hl[0]) + off;
                    break;
                case FILE_OPMINUS:
                    offset = ((p->hl[3]<<24)|(p->hl[2]<<16)|
                              (p->hl[1]<<8)|p->hl[0]) - off;
                    break;
                case FILE_OPMULTIPLY:
                    offset = ((p->hl[3]<<24)|(p->hl[2]<<16)|
                              (p->hl[1]<<8)|p->hl[0]) * off;
                    break;
                case FILE_OPDIVIDE:
                    if (off == 0) {
                        file_error(ms, 0, "Division by zero");
                        return -1;
                    }
                    offset = ((p->hl[3]<<24)|(p->hl[2]<<16)|
                              (p->hl[1]<<8)|p->hl[0]) / off;
                    break;
                case FILE_OPMODULO:
                    if (off == 0) {
                        file_error(ms, 0, "Modulo by zero");
                        return -1;
                    }
                    offset = ((p->hl[3]<<24)|(p->hl[2]<<16)|
                              (p->hl[1]<<8)|p->hl[0]) % off;
                    break;
                }
            } else
                offset = (p->hl[3]<<24)|(p->hl[2]<<16)|
                         (p->hl[1]<<8)|p->hl[0];
            if (m->in_op & FILE_OPINVERSE)
                offset = ~offset;
            break;
        case FILE_MELONG:
            if (OFFSET_OOB(nbytes, offset, 4))
                return 0;
            if (off) {
                switch (m->in_op & FILE_OPS_MASK) {
                case FILE_OPAND:
                    offset = ((p->hl[1]<<24)|(p->hl[0]<<16)|
                              (p->hl[3]<<8)|p->hl[2]) & off;
                    break;
                case FILE_OPOR:
                    offset = ((p->hl[1]<<24)|(p->hl[0]<<16)|
                              (p->hl[3]<<8)|p->hl[2]) | off;
                    break;
                case FILE_OPXOR:
                    offset = ((p->hl[1]<<24)|(p->hl[0]<<16)|
                              (p->hl[3]<<8)|p->hl[2]) ^ off;
                    break;
                case FILE_OPADD:
                    offset = ((p->hl[1]<<24)|(p->hl[0]<<16)|
                              (p->hl[3]<<8)|p->hl[2]) + off;
                    break;
                case FILE_OPMINUS:
                    offset = ((p->hl[1]<<24)|(p->hl[0]<<16)|
                              (p->hl[3]<<8)|p->hl[2]) - off;
                    break;
                case FILE_OPMULTIPLY:
                    offset = ((p->hl[1]<<24)|(p->hl[0]<<16)|
                              (p->hl[3]<<8)|p->hl[2]) * off;
                    break;
                case FILE_OPDIVIDE:
                    if (off == 0) {
                        file_error(ms, 0, "Division by zero");
                        return -1;
                    }
                    offset = ((p->hl[1]<<24)|(p->hl[0]<<16)|
                              (p->hl[3]<<8)|p->hl[2]) / off;
                    break;
                case FILE_OPMODULO:
                    if (off == 0) {
                        file_error(ms, 0, "Modulo by zero");
                        return -1;
                    }
                    offset = ((p->hl[1]<<24)|(p->hl[0]<<16)|
                              (p->hl[3]<<8)|p->hl[2]) % off;
                    break;
                }
            } else
                offset = (p->hl[1]<<24)|(p->hl[0]<<16)|
                         (p->hl[3]<<8)|p->hl[2];
            if (m->in_op & FILE_OPINVERSE)
                offset = ~offset;
            break;
        case FILE_LONG:
            if (OFFSET_OOB(nbytes, offset, 4))
                return 0;
            if (off) {
                switch (m->in_op & FILE_OPS_MASK) {
                case FILE_OPAND:
                    offset = p->l & off;
                    break;
                case FILE_OPOR:
                    offset = p->l | off;
                    break;
                case FILE_OPXOR:
                    offset = p->l ^ off;
                    break;
                case FILE_OPADD:
                    offset = p->l + off;
                    break;
                case FILE_OPMINUS:
                    offset = p->l - off;
                    break;
                case FILE_OPMULTIPLY:
                    offset = p->l * off;
                    break;
                case FILE_OPDIVIDE:
                    if (off == 0) {
                        file_error(ms, 0, "Division by zero");
                        return -1;
                    }
                    offset = p->l / off;
                    break;
                case FILE_OPMODULO:
                    if (off == 0) {
                        file_error(ms, 0, "Modulo by zero");
                        return -1;
                    }
                    offset = p->l % off;
                    break;
                }
            } else
                offset = p->l;
            if (m->in_op & FILE_OPINVERSE)
                offset = ~offset;
            break;
        default:
            break;
        }

        switch (m->in_type) {
        case FILE_LEID3:
        case FILE_BEID3:
            offset = ((((offset >>  0) & 0x7f) <<  0) |
                      (((offset >>  8) & 0x7f) <<  7) |
                      (((offset >> 16) & 0x7f) << 14) |
                      (((offset >> 24) & 0x7f) << 21)) + 10;
            break;
        default:
            break;
        }

        if (m->flag & INDIROFFADD) {
            offset += ms->c.li[cont_level-1].off;
            if (offset == 0) {
                if ((ms->flags & MAGIC_DEBUG) != 0)
                    fprintf(stderr, "indirect *zero* offset\n");
                return 0;
            }
        }
        if (mcopy(ms, p, m->type, 0, s, offset, nbytes, count) == -1)
            return -1;
        ms->offset = offset;
    }

    /* Verify we have enough data to match magic type */
    switch (m->type) {
    case FILE_BYTE:
        if (OFFSET_OOB(nbytes, offset, 1))
            return 0;
        break;

    case FILE_SHORT:
    case FILE_BESHORT:
    case FILE_LESHORT:
        if (OFFSET_OOB(nbytes, offset, 2))
            return 0;
        break;

    case FILE_LONG:
    case FILE_BELONG:
    case FILE_LELONG:
    case FILE_MELONG:
    case FILE_DATE:
    case FILE_BEDATE:
    case FILE_LEDATE:
    case FILE_MEDATE:
    case FILE_LDATE:
    case FILE_BELDATE:
    case FILE_LELDATE:
    case FILE_MELDATE:
    case FILE_FLOAT:
    case FILE_BEFLOAT:
    case FILE_LEFLOAT:
        if (OFFSET_OOB(nbytes, offset, 4))
            return 0;
        break;

    case FILE_DOUBLE:
    case FILE_BEDOUBLE:
    case FILE_LEDOUBLE:
        if (OFFSET_OOB(nbytes, offset, 8))
            return 0;
        break;

    case FILE_STRING:
    case FILE_PSTRING:
    case FILE_SEARCH:
        if (OFFSET_OOB(nbytes, offset, m->vallen))
            return 0;
        break;

    case FILE_REGEX:
        if (nbytes < offset)
            return 0;
        break;

    case FILE_INDIRECT:
        if (offset == 0)
            return 0;
        if (nbytes < offset)
            return 0;
        sbuf = ms->o.buf;
        soffset = ms->offset;
        ms->o.buf = NULL;
        ms->offset = 0;
        rv = file_softmagic(ms, s + offset, nbytes - offset,
            recursion_level, BINTEST, text);
        if ((ms->flags & MAGIC_DEBUG) != 0)
            fprintf(stderr, "indirect @offs=%u[%d]\n", offset, rv);
        rbuf = ms->o.buf;
        ms->o.buf = sbuf;
        ms->offset = soffset;
        if