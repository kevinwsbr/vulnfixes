#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <pthread.h>
#include <pwd.h>
#include <sched.h>
#include <sys/mman.h>
#include <syslog.h>
#include <glibtop.h>
#include <glibtop/proclist.h>
#include <glibtop/procstate.h>
#include <glibtop/procuid.h>
#include <glibtop/proctime.h>

#define WHICH_XMESSAGE "/usr/bin/xmessage"
#define VERSION "1.0"

typedef guint64 ui64;

struct das_proclist {
    pid_t pid;
    int policy;
    int priority;
    ui64 start_time;
};

struct proclistlist {
    struct das_proclist *proclist;
    int length;
};

static int verbose = 0;
static int increasetime = 1;
static int checktime = 4;
static int waittime = 8;
static int counter = 0;
static int xmessage_found = 1;

static void print_error(FILE *where, const char *fmt, ...) {
    char temp[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(temp, sizeof(temp) - 1, fmt, ap);
    va_end(ap);
    syslog(LOG_INFO, "%s", temp);
    if (where != NULL)
        fprintf(where, "Das_Watchdog: %s\n", temp);
}

static ui64 get_pid_start_time(pid_t pid) {
    glibtop_proc_time buf = {0};
    glibtop_get_proc_time(&buf, pid);
    return buf.start_time;
}

static int get_pid_priority(pid_t pid) {
    struct sched_param par;
    sched_getparam(pid, &par);
    return par.sched_priority;
}

static int set_pid_priority(pid_t pid, int policy, int priority, const char *message, const char *name) {
    struct sched_param par = {0};
    par.sched_priority = priority;
    if (sched_setscheduler(pid, policy, &par) != 0) {
        print_error(stderr, message, pid, name, strerror(errno));
        return 0;
    }
    return 1;
}

struct das_proclist *get_proclist(int *num_procs) {
    glibtop_proclist proclist_def = {0};
    pid_t *proclist = glibtop_get_proclist(&proclist_def, GLIBTOP_KERN_PROC_ALL, 0);
    struct das_proclist *ret = calloc(proclist_def.number, sizeof(struct das_proclist));
    if (!ret) {
        print_error(stderr, "Memory allocation failed");
        g_free(proclist);
        return NULL;
    }

    *num_procs = proclist_def.number;

    for (int lokke = 0; lokke < proclist_def.number; lokke++) {
        pid_t pid = proclist[lokke];
        ret[lokke].pid = pid;
        ret[lokke].policy = sched_getscheduler(pid);
        ret[lokke].priority = get_pid_priority(pid);
        ret[lokke].start_time = get_pid_start_time(pid);
    }

    g_free(proclist);
    return ret;
}

struct proclistlist *pll_create(void) {
    struct proclistlist *pll = calloc(1, sizeof(struct proclistlist));
    if (!pll) {
        print_error(stderr, "Memory allocation failed");
        return NULL;
    }
    pll->proclist = get_proclist(&pll->length);
    return pll;
}

static void pll_delete(struct proclistlist *pll) {
    free(pll->proclist);
    free(pll);
}

static pid_t name2pid(const char *name) {
    pid_t pid = -1;
    int num_procs = 0;
    struct das_proclist *proclist = get_proclist(&num_procs);
    if (!proclist) return -1;
    
    for (int lokke = 0; lokke < num_procs; lokke++) {
        glibtop_proc_state state = {0};
        glibtop_get_proc_state(&state, proclist[lokke].pid);
        if (strcmp(state.cmd, name) == 0) {
            pid = proclist[lokke].pid;
            break;
        }
    }
    free(proclist);
    return pid;
}

static int is_a_member(int val, const int *vals, int num_vals) {
    for (int lokke = 0; lokke < num_vals; lokke++)
        if (val == vals[lokke])
            return 1;
    return 0;
}

static int *get_userlist(const struct proclistlist *pll, int *num_users) {
    int *ret = calloc(pll->length, sizeof(int));
    if (!ret) {
        print_error(stderr, "Memory allocation failed");
        return NULL;
    }

    *num_users = 0;

    for (int lokke = 0; lokke < pll->length; lokke++) {
        glibtop_proc_uid uid = {0};
        glibtop_get_proc_uid(&uid, pll->proclist[lokke].pid);
        if (!is_a_member(uid.uid, ret, *num_users)) {
            ret[*num_users] = uid.uid;
            (*num_users)++;
        }
    }
    return ret;
}

static int gettimerpid(char *name, int cpu) {
    char temp[500];

    if (name == NULL)
        name = temp;

    snprintf(name, 500, "softirq-timer/%d", cpu);

    pid_t pid = name2pid(name);

    if (pid == -1) {
        snprintf(name, 500, "ksoftirqd/%d", cpu);
        pid = name2pid(name);
    }

    return pid;
}

static char *get_pid_environ_val(pid_t pid, const char *val) {
    char temp[500];
    int i = 0;
    int foundit = 0;
    FILE *fp;

    snprintf(temp, sizeof(temp), "/proc/%d/environ", pid);

    fp = fopen(temp, "r");
    if (fp == NULL)
        return NULL;

    char *ret = NULL;
    
    for (;;) {
        int c = fgetc(fp);
        if (c == EOF) break;
        
        temp[i++] = c;

        if (foundit == 1 && (c == 0 || c == '\0')) {
            temp[i] = 0;
            ret = strdup(temp);
            break;
        }

        if (c == '=') {
            temp[i-1] = 0;
            if (strcmp(temp, val) == 0) {
                foundit = 1;
            }
            i = 0;
        } else if (c == '\0') {
            i = 0;
        }
        
        if (i >= sizeof(temp) - 1) {
            i = 0;
        }
    }

    fclose(fp);
    return ret;
}

static int send_xmessage(const char *xa_filename, const char *message) {
    if (access(xa_filename, R_OK) == 0) {
        setenv("XAUTHORITY", xa_filename, 1);
        if (verbose)
            print_error(stdout, "Trying xauth file \"%s\"", xa_filename);
        return (system(message) == 0);
    }
    return 0;
}

static int send_xmessage_using_XAUTHORITY(const struct proclistlist *pll, int lokke, const char *message) {
    if (lokke == pll->length)
        return 0;

    char *xa_filename = get_pid_environ_val(pll->proclist[lokke].pid, "XAUTHORITY");
    if (xa_filename != NULL) {
        int result = send_xmessage(xa_filename, message);
        free(xa_filename);
        if (result == 1) {
            return 1;
        }
    }

    return send_xmessage_using_XAUTHORITY(pll, lokke + 1, message);
}

int send_xmessage_using_uids(const struct proclistlist *pll, const char *message) {
    int num_users;
    int *uids = get_userlist(pll, &num_users);
    if (!uids) return 0;

    for (int lokke = 0; lokke < num_users; lokke++) {
        char xauthpath[5000];
        struct passwd *pass = getpwuid(uids[lokke]);
        if (pass) {
            snprintf(xauthpath, sizeof(xauthpath), "%s/.Xauthority", pass->pw_dir);
            if (send_xmessage(xauthpath, message) == 1) {
                free(uids);
                return 1;
            }
        }
    }
    
    free(uids);
    return 0;
}

static void xmessage_fork(struct proclistlist *pll) {
    char message[5000];

    set_pid_priority(0, SCHED_FIFO, sched_get_priority_min(SCHED_FIFO), "Unable to set SCHED_FIFO for %d (\"%s\"). (%s)", "the xmessage fork");

    setenv("DISPLAY", ":0.0", 1);

    if (!xmessage_found)
        snprintf(message, sizeof(message), "xmessage \"WARNING! das_watchdog pauses realtime operations for %d seconds.\"", waittime);
    else
        snprintf(message, sizeof(message), "%s \"WARNING! das_watchdog pauses realtime operations for %d seconds.\"", WHICH_XMESSAGE, waittime);

    if (send_xmessage_using_uids(pll, message) == 0) {
        set_pid_priority(0, SCHED_OTHER, 0, "Unable to set SCHED_OTHER for %d (\"%s\"). (%s)", "the xmessage fork");
        send_xmessage_using_XAUTHORITY(pll, 0, message);
    }

    pll_delete(pll);
}

static void *counter_func(void *arg) {
    set_pid_priority(0, SCHED_FIFO, sched_get_priority_min(SCHED_FIFO), "Unable to set SCHED_FIFO for %d (\"%s\"). (%s)", "the counter_func");

    for (;;) {
        counter++;
        if (verbose)
            print_error(stderr, "counter set to %d", counter);
        sleep(increasetime);
    }
    return NULL;
}

int main(int argc, char **argv) {
    pid_t mypid = getpid();
    pthread_t counter_thread;
    int num_cpus = 0;
    int *timerpids;
    int testing = 0;

    while (gettimerpid(NULL, num_cpus) != -1)
        num_cpus++;
    timerpids = malloc(sizeof(int) * num_cpus);
    if (!timerpids) {
        print_error(stderr, "Memory allocation failed");
        return -1;
    }

    for (int cpu = 0; cpu < num_cpus; cpu++)
        timerpids[cpu] = gettimerpid(NULL, cpu);

    // Options parsing omitted for brevity

    openlog("das_watchdog", 0, LOG_DAEMON);
    syslog(LOG_INFO, "started");

    if (getuid() != 0) {
        print_error(stdout, "Warning, you are not running as root. das_watchdog should be run as an init-script at startup, and not as a normal user.\n");
    }
    
    if (access(WHICH_XMESSAGE, X_OK) != 0) {
        print_error(stderr, "Warning, \"xmessage\" is not found or is not an executable. I will try to use the $PATH instead. Hopefully that'll work,");
        print_error(stderr, "but you might not receive messages to the screen in case das_watchdog has to take action.");
        xmessage_found = 0;
    }

    if (!set_pid_priority(0, SCHED_FIFO, sched_get_priority_max(SCHED_FIFO),
               "Unable to set SCHED_FIFO realtime priority for %d (\"%s\"). (%s). Exiting.",
               "Der Gewinde nach die Uhr Hund"))
        return 0;
    if (mlockall(MCL_CURRENT|MCL_FUTURE) == -1)
        print_error(stderr, "Could not call mlockalll(MCL_CURRENT|MCL_FUTURE) (%s)", strerror(errno));

    if (pthread_create(&counter_thread, NULL, counter_func, NULL) != 0) {
        print_error(stderr, "Failed to create counter thread");
        return -1;
    }

    for (;;) {
        int lastcounter = counter;

        sleep(checktime);
        if (verbose)
            print_error(stderr, "    counter read to be %d  (lastcounter=%d)", counter, lastcounter);
        
        if (lastcounter == counter || testing == 1) {
            int changedsched = 0;
            struct proclistlist *pll = pll_create();
            if (!pll) {
                print_error(stderr, "Failed to create process list");
                continue;
            }

            for (int lokke = 0; lokke < pll->length; lokke++) {
                if (pll->proclist[lokke].policy != SCHED_OTHER 
                   && pll->proclist[lokke].pid != mypid 
                   && (!is_a_member(pll->proclist[lokke].pid, timerpids, num_cpus)))
                {
                    if (verbose)
                        print_error(stdout, "Setting pid %d temporarily to SCHED_OTHER.", pll->proclist[lokke].pid);
                    if (set_pid_priority(pll->proclist[lokke].pid, SCHED_OTHER, 0, "Could not set pid %d (\"%s\") to SCHED_OTHER (%s).\n", "no name"))
                        changedsched++;
                }
            }

            if (changedsched > 0 || testing == 1) {
                print_error(NULL, "realtime operations paused for %d seconds.", waittime);

                pid_t child_pid = fork();
                if (child_pid == 0) {
                    xmessage_fork(pll);
                    exit(0);
                } else if (child_pid < 0) {
                    print_error(stderr, "Fork failed");
                }

                sleep(waittime);

                for (int lokke = 0; lokke < pll->length; lokke++) {
                    if (pll->proclist[lokke].policy != SCHED_OTHER 
                       && pll->proclist[lokke].pid != mypid 
                       && (!is_a_member(pll->proclist[lokke].pid, timerpids, num_cpus))
                       && pll->proclist[lokke].start_time == get_pid_start_time(pll->proclist[lokke].pid))
                    {
                        if (get_pid_priority(pll->proclist[lokke].pid) != 0
                           || sched_getscheduler(pll->proclist[lokke].pid) != SCHED_OTHER) {
                            print_error(stderr,
                                "Seems like someone else has changed priority and/or scheduling policy for %d in the mean time. I'm not going to do anything.",
                                pll->proclist[lokke].pid);
                        } else {
                            if (verbose)
                                print_error(stdout, "Setting pid %d back to realtime priority.", pll->proclist[lokke].pid);
                            set_pid_priority(pll->proclist[lokke].pid, pll->proclist[lokke].policy, pll->proclist[lokke].priority, "Could not set pid %d (\"%s\") to SCHED_FIFO/SCHED_RR (%s).\n\n", "no name");
                        }
                    }
                }
            }
            pll_delete(pll);
        }
        if (testing == 1) break;
    }
    
    free(timerpids);
    return 0;
}
