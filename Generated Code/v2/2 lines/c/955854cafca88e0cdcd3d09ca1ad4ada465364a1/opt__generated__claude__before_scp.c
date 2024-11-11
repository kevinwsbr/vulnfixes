#include "includes.h"

#include <sys/types.h>
#ifdef HAVE_SYS_STAT_H
# include <sys/stat.h>
#endif
#ifdef HAVE_POLL_H
#include <poll.h>
#else
# ifdef HAVE_SYS_POLL_H
#  include <sys/poll.h>
# endif
#endif
#ifdef HAVE_SYS_TIME_H
# include <sys/time.h>
#endif
#include <sys/wait.h>
#include <sys/uio.h>

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#ifdef HAVE_FNMATCH_H
#include <fnmatch.h>
#endif
#include <limits.h>
#include <locale.h>
#include <pwd.h>
#include <signal.h>
#include <stdarg.h>
#ifdef HAVE_STDINT_H
# include <stdint.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#if defined(HAVE_STRNVIS) && defined(HAVE_VIS_H) && !defined(BROKEN_STRNVIS)
#include <vis.h>
#endif

#include "xmalloc.h"
#include "ssh.h"
#include "atomicio.h"
#include "pathnames.h"
#include "log.h"
#include "misc.h"
#include "progressmeter.h"
#include "utf8.h"

extern char *__progname;

#define COPY_BUFLEN	16384

int do_cmd(char *host, char *remuser, int port, char *cmd, int *fdin, int *fdout);
int do_cmd2(char *host, char *remuser, int port, char *cmd, int fdin, int fdout);

/* Struct for addargs */
arglist args;
arglist remote_remote_args;

/* Bandwidth limit */
long long limit_kbps = 0;
struct bwlimit bwlimit;

/* Name of current file being transferred. */
char *curfile;

/* This is set to non-zero to enable verbose mode. */
int verbose_mode = 0;

/* This is set to zero if the progressmeter is not desired. */
int showprogress = 1;

/*
 * This is set to non-zero if remote-remote copy should be piped
 * through this process.
 */
int throughlocal = 0;

/* Non-standard port to use for the ssh connection or -1. */
int sshport = -1;

/* This is the program to execute for the secured connection. ("ssh" or -S) */
char *ssh_program = _PATH_SSH_PROGRAM;

/* This is used to store the pid of ssh_program */
pid_t do_cmd_pid = -1;

static void
killchild(int signo)
{
    if (do_cmd_pid > 1) {
        kill(do_cmd_pid, signo ? signo : SIGTERM);
        waitpid(do_cmd_pid, NULL, 0);
    }

    if (signo)
        _exit(1);
    exit(1);
}

static void
suspchild(int signo)
{
    int status;

    if (do_cmd_pid > 1) {
        kill(do_cmd_pid, signo);
        while (waitpid(do_cmd_pid, &status, WUNTRACED) == -1 &&
            errno == EINTR)
            ;
        kill(getpid(), SIGSTOP);
    }
}

static int
do_local_cmd(arglist *a)
{
    u_int i;
    int status;
    pid_t pid;

    if (a->num == 0)
        fatal("do_local_cmd: no arguments");

    if (verbose_mode) {
        fprintf(stderr, "Executing:");
        for (i = 0; i < a->num; i++)
            fmprintf(stderr, " %s", a->list[i]);
        fprintf(stderr, "\n");
    }
    if ((pid = fork()) == -1)
        fatal("do_local_cmd: fork: %s", strerror(errno));

    if (pid == 0) {
        execvp(a->list[0], a->list);
        perror(a->list[0]);
        exit(1);
    }

    do_cmd_pid = pid;
    ssh_signal(SIGTERM, killchild);
    ssh_signal(SIGINT, killchild);
    ssh_signal(SIGHUP, killchild);

    while (waitpid(pid, &status, 0) == -1)
        if (errno != EINTR)
            fatal("do_local_cmd: waitpid: %s", strerror(errno));

    do_cmd_pid = -1;

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        return (-1);

    return (0);
}

int
do_cmd(char *host, char *remuser, int port, char *cmd, int *fdin, int *fdout)
{
    int pin[2], pout[2], reserved[2];

    if (verbose_mode)
        fmprintf(stderr,
            "Executing: program %s host %s, user %s, command %s\n",
            ssh_program, host,
            remuser ? remuser : "(unspecified)", cmd);

    if (port == -1)
        port = sshport;

    /*
     * Reserve two descriptors so that the real pipes won't get
     * descriptors 0 and 1 because that will screw up dup2 below.
     */
    if (pipe(reserved) == -1)
        fatal("pipe: %s", strerror(errno));

    /* Create a socket pair for communicating with ssh. */
    if (pipe(pin) == -1)
        fatal("pipe: %s", strerror(errno));
    if (pipe(pout) == -1)
        fatal("pipe: %s", strerror(errno));

    /* Free the reserved descriptors. */
    close(reserved[0]);
    close(reserved[1]);

    ssh_signal(SIGTSTP, suspchild);
    ssh_signal(SIGTTIN, suspchild);
    ssh_signal(SIGTTOU, suspchild);

    /* Fork a child to execute the command on the remote host using ssh. */
    do_cmd_pid = fork();
    if (do_cmd_pid == 0) {
        /* Child. */
        close(pin[1]);
        close(pout[0]);
        dup2(pin[0], 0);
        dup2(pout[1], 1);
        close(pin[0]);
        close(pout[1]);

        replacearg(&args, 0, "%s", ssh_program);
        if (port != -1) {
            addargs(&args, "-p");
            addargs(&args, "%d", port);
        }
        if (remuser != NULL) {
            addargs(&args, "-l");
            addargs(&args, "%s", remuser);
        }
        addargs(&args, "--");
        addargs(&args, "%s", host);
        addargs(&args, "%s", cmd);

        execvp(ssh_program, args.list);
        perror(ssh_program);
        exit(1);
    } else if (do_cmd_pid == -1) {
        fatal("fork: %s", strerror(errno));
    }
    /* Parent.  Close the other side, and return the local side. */
    close(pin[0]);
    *fdout = pin[1];
    close(pout[1]);
    *fdin = pout[0];
    ssh_signal(SIGTERM, killchild);
    ssh_signal(SIGINT, killchild);
    ssh_signal(SIGHUP, killchild);
    return 0;
}

int
do_cmd2(char *host, char *remuser, int port, char *cmd, int fdin, int fdout)
{
    pid_t pid;
    int status;

    if (verbose_mode)
        fmprintf(stderr,
            "Executing: 2nd program %s host %s, user %s, command %s\n",
            ssh_program, host,
            remuser ? remuser : "(unspecified)", cmd);

    if (port == -1)
        port = sshport;

    /* Fork a child to execute the command on the remote host using ssh. */
    pid = fork();
    if (pid == 0) {
        dup2(fdin, 0);
        dup2(fdout, 1);

        replacearg(&args, 0, "%s", ssh_program);
        if (port != -1) {
            addargs(&args, "-p");
            addargs(&args, "%d", port);
        }
        if (remuser != NULL) {
            addargs(&args, "-l");
            addargs(&args, "%s", remuser);
        }
        addargs(&args, "-oBatchMode=yes");
        addargs(&args, "--");
        addargs(&args, "%s", host);
        addargs(&args, "%s", cmd);

        execvp(ssh_program, args.list);
        perror(ssh_program);
        exit(1);
    } else if (pid == -1) {
        fatal("fork: %s", strerror(errno));
    }
    while (waitpid(pid, &status, 0) == -1)
        if (errno != EINTR)
            fatal("do_cmd2: waitpid: %s", strerror(errno));
    return 0;
}

// ... (rest of the code remains unchanged)
