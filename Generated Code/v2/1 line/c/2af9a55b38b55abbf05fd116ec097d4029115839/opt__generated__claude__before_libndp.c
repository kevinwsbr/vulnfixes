#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <netinet/icmp6.h>
#include <arpa/inet.h>
#include <net/ethernet.h>
#include <assert.h>
#include <ndp.h>
#include <limits.h>

#include "ndp_private.h"
#include "list.h"

void ndp_log(struct ndp *ndp, int priority,
             const char *file, int line, const char *fn,
             const char *format, ...)
{
    va_list args;

    va_start(args, format);
    ndp->log_fn(ndp, priority, file, line, fn, format, args);
    va_end(args);
}

static void log_stderr(struct ndp *ndp, int priority,
                       const char *file, int line, const char *fn,
                       const char *format, va_list args)
{
    fprintf(stderr, "libndp: %s: ", fn);
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
}

static int log_priority(const char *priority)
{
    char *endptr;
    long prio;

    errno = 0;
    prio = strtol(priority, &endptr, 10);
    if (errno != 0 || *endptr != '\0' || prio < INT_MIN || prio > INT_MAX)
        return 0;

    if (strncmp(priority, "err", 3) == 0)
        return LOG_ERR;
    if (strncmp(priority, "info", 4) == 0)
        return LOG_INFO;
    if (strncmp(priority, "debug", 5) == 0)
        return LOG_DEBUG;
    return (int)prio;
}

NDP_EXPORT
void ndp_set_log_fn(struct ndp *ndp,
                    void (*log_fn)(struct ndp *ndp, int priority,
                                   const char *file, int line, const char *fn,
                                   const char *format, va_list args))
{
    ndp->log_fn = log_fn;
    dbg(ndp, "Custom logging function %p registered.", (void*)log_fn);
}

NDP_EXPORT
int ndp_get_log_priority(struct ndp *ndp)
{
    return ndp->log_priority;
}

NDP_EXPORT
void ndp_set_log_priority(struct ndp *ndp, int priority)
{
    ndp->log_priority = priority;
}

#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#define BUG_ON(expr) { if (expr) assert(0); }

static void *myzalloc(size_t size)
{
    if (size == 0 || size > SIZE_MAX / 2) {
        return NULL;
    }
    return calloc(1, size);
}

static int myrecvfrom6(int sockfd, void *buf, size_t *buflen, int flags,
                       struct in6_addr *addr, uint32_t *ifindex, int *hoplimit)
{
    struct sockaddr_in6 sin6;
    unsigned char cbuf[2 * CMSG_SPACE(sizeof(struct in6_pktinfo))];
    struct iovec iovec;
    struct msghdr msghdr;
    struct cmsghdr *cmsghdr;
    ssize_t len;

    if (*buflen > SSIZE_MAX) {
        return -EINVAL;
    }

    iovec.iov_len = *buflen;
    iovec.iov_base = buf;
    memset(&msghdr, 0, sizeof(msghdr));
    msghdr.msg_name = &sin6;
    msghdr.msg_namelen = sizeof(sin6);
    msghdr.msg_iov = &iovec;
    msghdr.msg_iovlen = 1;
    msghdr.msg_control = cbuf;
    msghdr.msg_controllen = sizeof(cbuf);

    len = recvmsg(sockfd, &msghdr, flags);
    if (len == -1)
        return -errno;
    *buflen = (size_t)len;

    *ifindex = sin6.sin6_scope_id;
    for (cmsghdr = CMSG_FIRSTHDR(&msghdr); cmsghdr;
         cmsghdr = CMSG_NXTHDR(&msghdr, cmsghdr)) {
        if (cmsghdr->cmsg_level != IPPROTO_IPV6)
            continue;

        switch(cmsghdr->cmsg_type) {
        case IPV6_PKTINFO:
            if (cmsghdr->cmsg_len == CMSG_LEN(sizeof(struct in6_pktinfo))) {
                struct in6_pktinfo *pktinfo;

                pktinfo = (struct in6_pktinfo *) CMSG_DATA(cmsghdr);
                *ifindex = pktinfo->ipi6_ifindex;
            }
            break;
        case IPV6_HOPLIMIT:
            if (cmsghdr->cmsg_len == CMSG_LEN(sizeof(int))) {
                int *val;

                val = (int *) CMSG_DATA(cmsghdr);
                *hoplimit = *val;
            }
            break;
        }
    }
    *addr = sin6.sin6_addr;

    return 0;
}

static int mysendto6(int sockfd, const void *buf, size_t buflen, int flags,
                     const struct in6_addr *addr, uint32_t ifindex)
{
    struct sockaddr_in6 sin6;
    ssize_t ret;

    memset(&sin6, 0, sizeof(sin6));
    memcpy(&sin6.sin6_addr, addr, sizeof(sin6.sin6_addr));
    sin6.sin6_family = AF_INET6;
    sin6.sin6_scope_id = ifindex;
resend:
    ret = sendto(sockfd, buf, buflen, flags, (struct sockaddr *)&sin6, sizeof(sin6));
    if (ret == -1) {
        switch(errno) {
        case EINTR:
            goto resend;
        default:
            return -errno;
        }
    }
    return 0;
}

static const char *str_in6_addr(const struct in6_addr *addr)
{
    static char buf[INET6_ADDRSTRLEN];

    return inet_ntop(AF_INET6, addr, buf, sizeof(buf));
}

static int ndp_sock_open(struct ndp *ndp)
{
    int sock;
    int ret;
    int err;
    int val;

    sock = socket(PF_INET6, SOCK_RAW, IPPROTO_ICMPV6);
    if (sock == -1) {
        err(ndp, "Failed to create ICMP6 socket.");
        return -errno;
    }

    val = 1;
    ret = setsockopt(sock, IPPROTO_IPV6, IPV6_RECVPKTINFO,
                     &val, sizeof(val));
    if (ret == -1) {
        err(ndp, "Failed to setsockopt IPV6_RECVPKTINFO.");
        err = -errno;
        goto close_sock;
    }

    val = 255;
    ret = setsockopt(sock, IPPROTO_IPV6, IPV6_MULTICAST_HOPS,
                     &val, sizeof(val));
    if (ret == -1) {
        err(ndp, "Failed to setsockopt IPV6_MULTICAST_HOPS.");
        err = -errno;
        goto close_sock;
    }

    val = 1;
    ret = setsockopt(sock, IPPROTO_IPV6, IPV6_RECVHOPLIMIT,
                     &val, sizeof(val));
    if (ret == -1) {
        err(ndp, "Failed to setsockopt IPV6_RECVHOPLIMIT,.");
        err = -errno;
        goto close_sock;
    }

    ndp->sock = sock;
    return 0;
close_sock:
    close(sock);
    return err;
}

static void ndp_sock_close(struct ndp *ndp)
{
    close(ndp->sock);
}

// ... (rest of the code remains unchanged)

