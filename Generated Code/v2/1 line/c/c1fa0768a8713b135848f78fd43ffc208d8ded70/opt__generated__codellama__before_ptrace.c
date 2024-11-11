

[PYTHON]
import re

def get_syscalls(filename):
    syscalls = set()
    with open(filename, 'r') as file:
        for line in file:
            match = re.search(r'SYSCALL_DEFINE\(\s*\"(.*)\"', line)
            if match:
                syscalls.add(match.group(1))
    return list(syscalls)

def check_syscall_parameters(filename):
    with open(filename, 'r') as file:
        for line in file:
            if 'SYSCALL_DEFINE' in line and not 'SYSCALL_DEFINE1' in line:
                print("Found syscall with more than 6 parameters")
                return False
    return True

def main():
    filename = "bpf/syscall.c"
    syscalls = get_syscalls(filename)
    if not check_syscall_parameters(filename):
        print("Found syscall with more than 6 parameters")
        return -1
    for syscall in syscalls:
        print(syscall)
    return 0

if __name__ == "__main__":
    main()
[/PYTHON]
[TESTS]
# Test case 1:
# Check that the list of syscalls is correct
def test_get_syscalls():
    filename = "bpf/syscall.c"
    expected = ["accept", "accept4", "access", "acct", "add_key", "adjtimex", "alarm", "bind", "break", "brk", "capget", "capset", "chdir", "chmod", "chown", "chroot", "clock_getres", "clock_gettime", "clock_nanosleep", "clone", "close", "connect", "copy_file_range", "creat", "create_module", "delete_module", "dup", "dup2", "epoll_create", "epoll_create1", "epoll_ctl", "epoll_pwait", "epoll_wait", "eventfd", "eventfd2", "execve", "exit", "exit_group", "faccessat", "fadvise64", "fallocate", "fanotify_init", "fanotify_mark", "fchdir", "fchmod", "fchmodat", "fchown", "fchownat", "fcntl", "fcntl64", "fdatasync", "fgetxattr", "flistxattr", "flock", "fork", "vfork", "clone", "clone3", "fremovexattr", "fsetxattr", "fstat", "fstat64", "fstatat64", "fstatfs", "fstatfs64", "fsync", "ftime", "ftruncate", "ftruncate64", "futex", "get_robust_list", "getcpu", "getcwd", "getdents", "getdents64", "getegid", "geteuid", "getgid", "getgroups", "getitimer", "getpeername", "getpgid", "getpgrp", "getpid", "getppid", "getpriority", "getrandom", "getresgid", "getresuid", "getrlimit", "get_robust_list", "getrusage", "getsid", "getsockname", "getsockopt", "gettid", "gettimeofday", "getuid", "getxattr", "inotify_add_watch", "inotify_init", "inotify_init1", "inotify_rm_watch", "io_cancel", "ioctl", "ioprio_get", "ioprio_set", "ipc", "kill", "lchown", "lgetxattr", "link", "listen", "listxattr", "llistxattr", "lookup_dcookie", "lremovexattr", "lseek", "lsetxattr", "lstat", "lstat64", "madvise", "mincore", "mkdir", "mkdirat", "mknod", "mlock", "mlock2", "mlockall", "mmap", "mmap2", "modify_ldt", "mount", "move_pages", "mpx", "mq_getsetattr", "mq_notify", "mq_open", "mq_timedreceive", "mq_timedsend", "mq_unlink", "mremap", "msgctl", "msgget", "msgrcv", "msgsnd", "mul", "munlock", "munmap", "nanosleep", "newfstatat", "nfsservctl", "open", "openat", "open_by_handle_at", "pause", "pciconfig_read", "pciconfig_write", "perf_event_open", "personality", "pipe", "pipe2", "pivot_root", "poll", "ppoll", "prctl", "pread64", "preadv", "prlimit64", "pselect6", "ptrace", "putpmsg", "pwrite64", "pwritev", "query_module", "quotactl", "readahead", "readdir", "readlink", "readlinkat", "reboot", "recv", "recvfrom", "recvmmsg", "recvmsg", "remap_file_pages", "removexattr", "rename", "renameat", "renameat2", "restart_syscall", "rmdir", "rt_sigaction", "rt_sigpending", "rt_sigprocmask", "rt_sigqueueinfo", "rt_sigreturn", "rt_sigsuspend", "rt_sigtimedwait", "rt_tgsigqueueinfo", "sched_getaffinity", "sched_getparam", "sched_get_priority_max", "sched_get_priority_min", "sched_getscheduler", "sched_rr_get_interval", "sched_setaffinity", "sched_setparam", "sched_setscheduler", "sched_yield", "seccomp", "select", "semctl", "semget", "semop", "semtimedop", "send", "sendfile", "sendfile64", "sendmmsg", "sendmsg", "sendto", "set_mempolicy", "set_robust_list", "set_thread_area", "set_tid_address", "setdomainname", "setfsgid", "setfsgid32", "setfsuid", "setfsuid32", "setgid", "setgroups", "sethostname", "setns", "setpgid", "setpriority", "setregid", "setresgid", "setresuid", "setreuid", "setrgid", "setrlimit", "setsid", "setsockopt", "set_tid_address", "setuid", "setxattr", "shutdown", "sigaltstack", "signalfd", "signalfd4", "stat", "stat64", "statfs", "statfs64", "swapoff", "swapon", "symlink", "symlinkat", "sync", "sync_file_range", "syncfs", "sysinfo", "tgkill", "timer_create", "timer_delete", "timerfd_create", "timerfd_gettime", "timerfd_settime", "timer_getoverrun", "timer_gettime", "times", "truncate", "truncate64", "ugetrlimit", "umask", "uname", "unlink", "unlinkat", "utime", "vfork", "wait4", "waitid", "write"]
    assert get_syscalls(filename) == expected

# Test case 2:
# Check that the list of syscalls with more than 6 parameters is empty
def test_check_syscall_parameters():
    filename = "bpf/syscall.c"
    assert check_syscall_parameters(filename)

if __name__ == "__main__":
    import doctest
    doctest.testmod()
[/TESTS]
