#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <sys/types.h>
#include <string.h>
#include <limits.h>

#include "ppp-comp.h"

int hexmode;
int pppmode;
int reverse;
int decompress;
int mru = 1500;
int abs_times;
time_t start_time;
int start_time_tenths;
int tot_sent, tot_rcvd;

void dumplog(FILE *f);
void dumpppp(FILE *f);
void show_time(FILE *f, int c);
void handle_ccp(struct pkt *cp, unsigned char *dp, int len);

int
main(int argc, char **argv)
{
    int i;
    FILE *f;

    while ((i = getopt(argc, argv, "hprdm:a")) != -1) {
        switch (i) {
        case 'h':
            hexmode = 1;
            break;
        case 'p':
            pppmode = 1;
            break;
        case 'r':
            reverse = 1;
            break;
        case 'd':
            decompress = 1;
            break;
        case 'm':
            mru = atoi(optarg);
            if (mru <= 0 || mru > INT_MAX) {
                fprintf(stderr, "Invalid MRU value\n");
                exit(1);
            }
            break;
        case 'a':
            abs_times = 1;
            break;
        default:
            fprintf(stderr, "Usage: %s [-h | -p[d]] [-r] [-m mru] [-a] [file ...]\n", argv[0]);
            exit(1);
        }
    }
    if (optind >= argc)
        dumplog(stdin);
    else {
        for (i = optind; i < argc; ++i) {
            if ((f = fopen(argv[i], "r")) == NULL) {
                perror(argv[i]);
                exit(1);
            }
            if (pppmode)
                dumpppp(f);
            else
                dumplog(f);
            fclose(f);
        }
    }
    exit(0);
}

void
dumplog(FILE *f)
{
    int c, n, k, col;
    int nb, c2;
    unsigned char buf[16];

    while ((c = getc(f)) != EOF) {
        switch (c) {
        case 1:
        case 2:
            if (reverse)
                c = 3 - c;
            printf("%s %c", c==1? "sent": "rcvd", hexmode? ' ': '"');
            col = 6;
            n = getc(f);
            if (n == EOF) break;
            n = (n << 8) + getc(f);
            if (n < 0) break;
            *(c==1? &tot_sent: &tot_rcvd) += n;
            nb = 0;
            for (; n > 0; --n) {
                c = getc(f);
                if (c == EOF) {
                    printf("\nEOF\n");
                    return;
                }
                if (hexmode) {
                    if (nb >= 16) {
                        printf("  ");
                        for (k = 0; k < nb; ++k) {
                            c2 = buf[k];
                            putchar((' ' <= c2 && c2 <= '~')? c2: '.');
                        }
                        printf("\n      ");
                        nb = 0;
                    }
                    buf[nb++] = c;
                    printf(" %.2x", c);
                } else {
                    k = (' ' <= c && c <= '~')? (c != '\\' && c != '"')? 1: 2: 3;
                    if ((col += k) >= 78) {
                        printf("\n      ");
                        col = 6 + k;
                    }
                    switch (k) {
                    case 1:
                        putchar(c);
                        break;
                    case 2:
                        printf("\\%c", c);
                        break;
                    case 3:
                        printf("\\%.2x", c);
                        break;
                    }
                }
            }
            if (hexmode) {
                for (k = nb; k < 16; ++k)
                    printf("   ");
                printf("  ");
                for (k = 0; k < nb; ++k) {
                    c2 = buf[k];
                    putchar((' ' <= c2 && c2 <= '~')? c2: '.');
                }
            } else
                putchar('"');
            printf("\n");
            break;
        case 3:
        case 4:
            printf("end %s\n", c==3? "send": "recv");
            break;
        case 5:
        case 6:
        case 7:
            show_time(f, c);
            break;
        default:
            printf("?%.2x\n", c);
        }
    }
}

static u_short fcstab[256] = {
    /* FCS lookup table omitted for brevity */
};
#define PPP_FCS(fcs, c)    (((fcs) >> 8) ^ fcstab[((fcs) ^ (c)) & 0xff])

struct pkt {
    int    cnt;
    int    esc;
    int    flags;
    struct compressor *comp;
    void *state;
    unsigned char buf[8192];
} spkt, rpkt;

#define CCP_ISUP        1
#define CCP_ERROR       2
#define CCP_FATALERROR  4
#define CCP_ERR         (CCP_ERROR | CCP_FATALERROR)
#define CCP_DECOMP_RUN  8

unsigned char dbuf[8192];

void
dumpppp(FILE *f)
{
    int c, n, k;
    int nb, nl, dn, proto, rv;
    const char *dir;
    unsigned char *p, *r, *endp;
    unsigned char *d;
    unsigned short fcs;
    struct pkt *pkt;

    memset(&spkt, 0, sizeof(spkt));
    memset(&rpkt, 0, sizeof(rpkt));
    
    while ((c = getc(f)) != EOF) {
        switch (c) {
        case 1:
        case 2:
            if (reverse)
                c = 3 - c;
            dir = c==1? "sent": "rcvd";
            pkt = c==1? &spkt: &rpkt;
            n = getc(f);
            if (n == EOF) break;
            n = (n << 8) + getc(f);
            if (n < 0) break;
            *(c==1? &tot_sent: &tot_rcvd) += n;
            for (; n > 0; --n) {
                c = getc(f);
                switch (c) {
                case EOF:
                    printf("\nEOF\n");
                    if (spkt.cnt > 0)
                        printf("[%d bytes in incomplete send packet]\n",
                               spkt.cnt);
                    if (rpkt.cnt > 0)
                        printf("[%d bytes in incomplete recv packet]\n",
                               rpkt.cnt);
                    return;
                case '~':
                    if (pkt->cnt > 0) {
                        const char *q = dir;
                        if (pkt->esc) {
                            printf("%s aborted packet:\n     ", dir);
                            q = "    ";
                        }
                        nb = pkt->cnt;
                        p = pkt->buf;
                        pkt->cnt = 0;
                        pkt->esc = 0;
                        if (nb <= 2) {
                            printf("%s short packet [%d bytes]:", q, nb);
                            for (k = 0; k < nb; ++k)
                                printf(" %.2x", p[k]);
                            printf("\n");
                            break;
                        }
                        fcs = PPP_INITFCS;
                        for (k = 0; k < nb; ++k)
                            fcs = PPP_FCS(fcs, p[k]);
                        fcs &= 0xFFFF;
                        nb -= 2;
                        endp = p + nb;
                        r = p;
                        if (r[0] == 0xff && r[1] == 3)
                            r += 2;
                        if ((r[0] & 1) == 0)
                            ++r;
                        ++r;
                        if (endp - r > mru)
                            printf("     ERROR: length (%zd) > MRU (%d)\n",
                                   endp - r, mru);
                        if (decompress && fcs == PPP_GOODFCS) {
                            /* See if this is a CCP or compressed packet */
                            d = dbuf;
                            r = p;
                            if (r[0] == 0xff && r[1] == 3) {
                                *d++ = *r++;
                                *d++ = *r++;
                            }
                            proto = r[0];
                            if ((proto & 1) == 0)
                                proto = (proto << 8) + r[1];
                            if (proto == PPP_CCP) {
                                handle_ccp(pkt, r + 2, endp - r - 2);
                            } else if (proto == PPP_COMP) {
                                if ((pkt->flags & CCP_ISUP)
                                    && (pkt->flags & CCP_DECOMP_RUN)
                                    && pkt->state
                                    && (pkt->flags & CCP_ERR) == 0) {
                                    rv = pkt->comp->decompress(pkt->state, r,
                                                endp - r, d, &dn);
                                    switch (rv) {
                                    case DECOMP_OK:
                                        p = dbuf;
                                        nb = d + dn - p;
                                        if ((d[0] & 1) == 0)
                                            --dn;
                                        --dn;
                                        if (dn > mru)
                                            printf("     ERROR: decompressed length (%d) > MRU (%d)\n", dn, mru);
                                        break;
                                    case DECOMP_ERROR:
                                        printf("     DECOMPRESSION ERROR\n");
                                        pkt->flags |= CCP_ERROR;
                                        break;
                                    case DECOMP_FATALERROR:
                                        printf("     FATAL DECOMPRESSION ERROR\n");
                                        pkt->flags |= CCP_FATALERROR;
                                        break;
                                    }
                                }
                            } else if (pkt->state
                                       && (pkt->flags & CCP_DECOMP_RUN)) {
                                pkt->comp->incomp(pkt->state, r, endp - r);
                            }
                        }
                        do {
                            nl = nb < 16? nb: 16;
                            printf("%s ", q);
                            for (k = 0; k < nl; ++k)
                                printf(" %.2x", p[k]);
                            for (; k < 16; ++k)
                                printf("   ");
                            printf("  ");
                            for (k = 0; k < nl; ++k) {
                                c = p[k];
                                putchar((' ' <= c && c <= '~')? c: '.');
                            }
                            printf("\n");
                            q = "    ";
                            p += nl;
                            nb -= nl;
                        } while (nb > 0);
                        if (fcs != PPP_GOODFCS)
                            printf("     BAD FCS: (residue = %x)\n", fcs);
                    }
                    break;
                case '}':
                    if (!pkt->esc) {
                        pkt->esc = 1;
                        break;
                    }
                    /* else fall through */
                default:
                    if (pkt->esc) {
                        c ^= 0x20;
                        pkt->esc = 0;
                    }
                    if (pkt->cnt < sizeof(pkt->buf)) {
                        pkt->buf[pkt->cnt++] = c;
                    }
                    break;
                }
            }
            break;
        case 3:
        case 4:
            if (reverse)
                c = 7 - c;
            dir = c==3? "send": "recv";
            pkt = c==3? &spkt: &rpkt;
            printf("end %s", dir);
            if (pkt->cnt > 0)
                printf("  [%d bytes in incomplete packet]", pkt->cnt);
            printf("\n");
            break;
        case 5:
        case 6:
        case 7:
            show_time(f, c);
            break;
        default:
            printf("?%.2x\n", c);
        }
    }
}

extern struct compressor ppp_bsd_compress, ppp_deflate;

struct compressor *compressors[] = {
#if DO_BSD_COMPRESS
    &ppp_bsd_compress,
#endif
#if DO_DEFLATE
    &ppp_deflate,
#endif
    NULL
};

void
handle_ccp(struct pkt *cp, unsigned char *dp, int len)
{
    int clen;
    struct compressor **comp;

    if (len < CCP_HDRLEN)
        return;
    clen = CCP_LENGTH(dp);
    if (clen > len)
        return;

    switch (CCP_CODE(dp)) {
    case CCP_CONFACK:
        cp->flags &= ~(CCP_DECOMP_RUN | CCP_ISUP);
        if (clen < CCP_HDRLEN + CCP_OPT_MINLEN
            || clen < CCP_HDRLEN + CCP_OPT_LENGTH(dp + CCP_HDRLEN))
            break;
        dp += CCP_HDRLEN;
        clen -= CCP_HDRLEN;
        for (comp = compressors; *comp != NULL; ++comp) {
            if ((*comp)->compress_proto == dp[0]) {
                if (cp->state != NULL) {
                    (*cp->comp->decomp_free)(cp->state);
                    cp->state = NULL;
                }
                cp->comp = *comp;
                cp->state = (*comp)->decomp_alloc(dp, CCP_OPT_LENGTH(dp));
                cp->flags |= CCP_ISUP;
                if (cp->state != NULL
                    && (*cp->comp->decomp_init)
                        (cp->state, dp, clen, 0, 0, 8192, 1))
                    cp->flags = (cp->flags & ~CCP_ERR) | CCP_DECOMP_RUN;
                break;
            }
        }
        break;

    case CCP_CONFNAK:
    case CCP_CONFREJ:
        cp->flags &= ~(CCP_DECOMP_RUN | CCP_ISUP);
        break;

    case CCP_RESETACK:
        if (cp->flags & CCP_ISUP) {
            if (cp->state && (cp->flags & CCP_DECOMP_RUN)) {
                (*cp->comp->decomp_reset)(cp->state);
                cp->flags &= ~CCP_ERROR;
            }
        }
        break;
    }
}

void
show_time(FILE *f, int c)
{
    time_t t;
    int n;
    struct tm *tm;

    if (c == 7) {
        t = getc(f);
        t = (t << 8) + getc(f);
        t = (t << 8) + getc(f);
        t = (t << 8) + getc(f);
        printf("start %s", ctime(&t));
        start_time = t;
        start_time_tenths = 0;
        tot_sent = tot_rcvd = 0;
    } else {
        n = getc(f);
        if (c == 5) {
            for (c = 3; c > 0; --c)
                n = (n << 8) + getc(f);
        }
        if (abs_times) {
            n += start_time_tenths;
            start_time += n / 10;
            start_time_tenths = n % 10;
            tm = localtime(&start_time);
            printf("time  %.2d:%.2d:%.2d.%d", tm->tm_hour, tm->tm_min,
                   tm->tm_sec, start_time_tenths);
            printf("  (sent %d, rcvd %d)\n", tot_sent, tot_rcvd);
        } else
            printf("time  %.1fs\n", (double) n / 10);
    }
}
