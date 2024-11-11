/* Dropbear Note: This file is based on OpenSSH 4.3p2. Avoid unnecessary 
   changes to simplify future updates */

/*
 * scp - secure remote copy.  This is basically patched BSD rcp which
 * uses ssh to do the data transfer (instead of using rcmd).
 *
 * NOTE: This version should NOT be suid root.  (This uses ssh to
 * do the transfer and ssh has the necessary privileges.)
 *
 * 1995 Timo Rinne <tri@iki.fi>, Tatu Ylonen <ylo@cs.hut.fi>
 *
 * As far as I am concerned, the code I have written for this software
 * can be used freely for any purpose.  Any derived versions of this
 * software must be clearly marked as such, and if the derived work is
 * incompatible with the protocol description in the RFC file, it must be
 * called by a name other than "ssh" or "Secure Shell".
 */
/*
 * Copyright (c) 1999 Theo de Raadt.  All rights reserved.
 * Copyright (c) 1999 Aaron Campbell.  All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * Parts from:
 *
 * Copyright (c) 1983, 1990, 1992, 1993, 1995
 *	The Regents of the University of California.  All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 */

#include "includes.h"
#include "atomicio.h"
#include "compat.h"
#include "scpmisc.h"
#include "progressmeter.h"

void bwlimit(int);

/* Struct for addargs */
arglist args;

/* Bandwidth limit */
off_t limit_rate = 0;

/* Name of current file being transferred. */
char *curfile;

/* This is set to non-zero to enable verbose mode. */
int verbose_mode = 0;

/* This is set to zero if the progressmeter is not desired. */
int showprogress = 1;

/* This is the program to execute for the secured connection. ("ssh" or -S) */
char *ssh_program = DROPBEAR_PATH_SSH_PROGRAM;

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
            fprintf(stderr, " %s", a->list[i]);
        fprintf(stderr, "\n");
    }
#if DROPBEAR_VFORK
    pid = vfork();
#else
    pid = fork();
#endif
    if (pid == -1)
        fatal("do_local_cmd: fork: %s", strerror(errno));

    if (pid == 0) {
        execvp(a->list[0], a->list);
        perror(a->list[0]);
#if DROPBEAR_VFORK
        _exit(1);
#else
        exit(1);
#endif
    }

    do_cmd_pid = pid;
    signal(SIGTERM, killchild);
    signal(SIGINT, killchild);
    signal(SIGHUP, killchild);

    while (waitpid(pid, &status, 0) == -1)
        if (errno != EINTR)
            fatal("do_local_cmd: waitpid: %s", strerror(errno));

    do_cmd_pid = -1;

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        return (-1);

    return (0);
}

static void
arg_setup(char *host, char *remuser, char *cmd)
{
    replacearg(&args, 0, "%s", ssh_program);
    if (remuser != NULL)
        addargs(&args, "-l%s", remuser);
    addargs(&args, "%s", host);
    addargs(&args, "%s", cmd);
}

int
do_cmd(char *host, char *remuser, char *cmd, int *fdin, int *fdout, int argc)
{
    int pin[2], pout[2], reserved[2];

    if (verbose_mode)
        fprintf(stderr,
            "Executing: program %s host %s, user %s, command %s\n",
            ssh_program, host,
            remuser ? remuser : "(unspecified)", cmd);

    /*
     * Reserve two descriptors so that the real pipes won't get
     * descriptors 0 and 1 because that will screw up dup2 below.
     */
    if (pipe(reserved) < 0)
        fatal("pipe: %s", strerror(errno));

    /* Create a socket pair for communicating with ssh. */
    if (pipe(pin) < 0)
        fatal("pipe: %s", strerror(errno));
    if (pipe(pout) < 0)
        fatal("pipe: %s", strerror(errno));

    /* Free the reserved descriptors. */
    close(reserved[0]);
    close(reserved[1]);

    /* uClinux needs to build the args here before vforking,
       otherwise we do it later on. */
#if DROPBEAR_VFORK
    arg_setup(host, remuser, cmd);
#endif

    /* Fork a child to execute the command on the remote host using ssh. */
#if DROPBEAR_VFORK
    do_cmd_pid = vfork();
#else
    do_cmd_pid = fork();
#endif

    if (do_cmd_pid == 0) {
        /* Child. */
        close(pin[1]);
        close(pout[0]);
        dup2(pin[0], 0);
        dup2(pout[1], 1);
        close(pin[0]);
        close(pout[1]);

#if !DROPBEAR_VFORK
        arg_setup(host, remuser, cmd);
#endif

        execvp(ssh_program, args.list);
        perror(ssh_program);
#if DROPBEAR_VFORK
        _exit(1);
#else
        exit(1);
#endif
    } else if (do_cmd_pid == -1) {
        fatal("fork: %s", strerror(errno));
    }

#if DROPBEAR_VFORK
    /* clean up command */
    /* pop cmd */
    xfree(args.list[args.num-1]);
    args.list[args.num-1]=NULL;
    args.num--;
    /* pop host */
    xfree(args.list[args.num-1]);
    args.list[args.num-1]=NULL;
    args.num--;
    /* pop user */
    if (remuser != NULL) {
        xfree(args.list[args.num-1]);
        args.list[args.num-1]=NULL;
        args.num--;
    }
#endif

    /* Parent.  Close the other side, and return the local side. */
    close(pin[0]);
    *fdout = pin[1];
    close(pout[1]);
    *fdin = pout[0];
    signal(SIGTERM, killchild);
    signal(SIGINT, killchild);
    signal(SIGHUP, killchild);
    return 0;
}
