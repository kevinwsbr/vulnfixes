#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <stdarg.h>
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
#include <string.h>
#include <stdlib.h>

#define TIMERCHECKS 0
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
  
  *num_procs = proclist_def.number;

  for (int i = 0; i < proclist_def.number; i++) {
    pid_t pid = proclist[i];
    ret[i].pid = pid;
    ret[i].policy = sched_getscheduler(pid);
    ret[i].priority = get_pid_priority(pid);
    ret[i].start_time = get_pid_start_time(pid);
  }

  g_free(proclist);

  return ret;
}

struct proclistlist *pll_create(void) {
  struct proclistlist *pll = calloc(1, sizeof(struct proclistlist));
  pll->proclist = get_proclist(&pll->length);
  return pll;
}

static void pll_delete(struct proclistlist *pll) {
  free(pll->proclist);
  free(pll);
}

static pid_t name2pid(const char *name) {
  int num_procs = 0;
  struct das_proclist *proclist = get_proclist(&num_procs);
  
  for (int i = 0; i < num_procs; i++) {
    glibtop_proc_state state;
    glibtop_get_proc_state(&state, proclist[i].pid);
    if (strcmp(state.cmd, name) == 0) {
      pid_t pid = proclist[i].pid;
      free(proclist);
      return pid;
    }
  }
  
  free(proclist);
  return -1;
}

static int is_a_member(int val, const int *vals, int num_vals) {
  for (int i = 0; i < num_vals; i++)
    if (val == vals[i])
      return 1;
  return 0;
}

static int *get_userlist(const struct proclistlist *pll, int *num_users) {
  int *ret = calloc(pll->length, sizeof(int));
  *num_users = 0;

  for (int i = 0; i < pll->length; i++) {
    glibtop_proc_uid uid;
    glibtop_get_proc_uid(&uid, pll->proclist[i].pid);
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

static int send_xmessage(const char *xa_filename, const char *message) {
  if (access(xa_filename, R_OK) == 0) {
    setenv("XAUTHORITY", xa_filename, 1);
    if (verbose)
      print_error(stdout, "Trying xauth file \"%s\"", xa_filename);
    if (system(message) == 0)
      return 1;
  }
  return 0;
}

static int send_xmessage_using_XAUTHORITY(const struct proclistlist *pll, int lokke, const char *message) {
  if (lokke == pll->length)
    return 0;

  char *xa_filename = get_pid_environ_val(pll->proclist[lokke].pid, "XAUTHORITY");
  if (xa_filename != NULL) {
    if (send_xmessage(xa_filename, message) == 1) {
      free(xa_filename);
      return 1;
    }
  }
  free(xa_filename);

  return send_xmessage_using_XAUTHORITY(pll, lokke + 1, message);
}

int send_xmessage_using_uids(const struct proclistlist *pll, const char *message) {
  int num_users;
  int *uids = get_userlist(pll, &num_users);
  
  for (int i = 0; i < num_users; i++) {
    char xauthpath[5000];
    struct passwd *pass = getpwuid(uids[i]);
    snprintf(xauthpath, sizeof(xauthpath), "%s/.Xauthority", pass->pw_dir);
    if (send_xmessage(xauthpath, message) == 1) {
      free(uids);
      return 1;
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
  // ... (rest of the main function remains unchanged)
}
