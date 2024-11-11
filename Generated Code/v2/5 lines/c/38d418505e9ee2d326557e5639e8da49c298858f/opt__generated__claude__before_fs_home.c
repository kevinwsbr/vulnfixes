#include "firejail.h"
#include <sys/mount.h>
#include <linux/limits.h>
#include <glob.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <grp.h>
#include <ftw.h>
#include <stdlib.h>
#include <string.h>

static void skel(const char *homedir, uid_t u, gid_t g) {
    char *fname = NULL;

    if (!arg_shell_none && (strcmp(cfg.shell,"/usr/bin/zsh") == 0 || strcmp(cfg.shell,"/bin/zsh") == 0)) {
        if (asprintf(&fname, "%s/.zshrc", homedir) == -1)
            errExit("asprintf");
        struct stat s;
        if (stat(fname, &s) == 0) {
            free(fname);
            return;
        }
        if (stat("/etc/skel/.zshrc", &s) == 0) {
            copy_file("/etc/skel/.zshrc", fname, u, g, 0644);
            fs_logger("clone /etc/skel/.zshrc");
        }
        else {
            touch_file_as_user(fname, u, g, 0644);
            fs_logger2("touch", fname);
        }
        free(fname);
    }
    else if (!arg_shell_none && strcmp(cfg.shell,"/bin/csh") == 0) {
        if (asprintf(&fname, "%s/.cshrc", homedir) == -1)
            errExit("asprintf");
        struct stat s;
        if (stat(fname, &s) == 0) {
            free(fname);
            return;
        }
        if (stat("/etc/skel/.cshrc", &s) == 0) {
            copy_file("/etc/skel/.cshrc", fname, u, g, 0644);
            fs_logger("clone /etc/skel/.cshrc");
        }
        else {
            touch_file_as_user(fname, u, g, 0644);
            fs_logger2("touch", fname);
        }
        free(fname);
    }
    else {
        if (asprintf(&fname, "%s/.bashrc", homedir) == -1)
            errExit("asprintf");
        struct stat s;
        if (stat(fname, &s) == 0) {
            free(fname);
            return;
        }
        if (stat("/etc/skel/.bashrc", &s) == 0) {
            copy_file("/etc/skel/.bashrc", fname, u, g, 0644);
            fs_logger("clone /etc/skel/.bashrc");
        }
        free(fname);
    }
}

static int store_xauthority(void) {
    fs_build_mnt_dir();

    char *src = NULL;
    char *dest = RUN_XAUTHORITY_FILE;
    FILE *fp = fopen(dest, "w");
    if (fp) {
        fprintf(fp, "\n");
        SET_PERMS_STREAM(fp, getuid(), getgid(), 0600);
        fclose(fp);
    }
    
    if (asprintf(&src, "%s/.Xauthority", cfg.homedir) == -1)
        errExit("asprintf");
    
    struct stat s;
    if (stat(src, &s) == 0) {
        if (is_link(src)) {
            fprintf(stderr, "Warning: invalid .Xauthority file\n");
            free(src);
            return 0;
        }

        copy_file_as_user(src, dest, getuid(), getgid(), 0600);
        fs_logger2("clone", dest);
        free(src);
        return 1;
    }
    
    free(src);
    return 0;
}

static int store_asoundrc(void) {
    fs_build_mnt_dir();

    char *src = NULL;
    char *dest = RUN_ASOUNDRC_FILE;
    FILE *fp = fopen(dest, "w");
    if (fp) {
        fprintf(fp, "\n");
        SET_PERMS_STREAM(fp, getuid(), getgid(), 0644);
        fclose(fp);
    }
    
    if (asprintf(&src, "%s/.asoundrc", cfg.homedir) == -1)
        errExit("asprintf");
    
    struct stat s;
    if (stat(src, &s) == 0) {
        if (is_link(src)) {
            char* rp = realpath(src, NULL);
            if (!rp) {
                fprintf(stderr, "Error: Cannot access %s\n", src);
                free(src);
                exit(1);
            }
            if (strncmp(rp, cfg.homedir, strlen(cfg.homedir)) != 0) {
                fprintf(stderr, "Error: .asoundrc is a symbolic link pointing to a file outside home directory\n");
                free(rp);
                free(src);
                exit(1);
            }
            free(rp);
        }

        copy_file_as_user(src, dest, getuid(), getgid(), 0644);
        fs_logger2("clone", dest);
        free(src);
        return 1;
    }
    
    free(src);
    return 0;
}

static void copy_xauthority(void) {
    char *src = RUN_XAUTHORITY_FILE;
    char *dest = NULL;
    if (asprintf(&dest, "%s/.Xauthority", cfg.homedir) == -1)
        errExit("asprintf");
    
    if (is_link(dest)) {
        fprintf(stderr, "Error: %s is a symbolic link\n", dest);
        free(dest);
        exit(1);
    }

    copy_file_as_user(src, dest, getuid(), getgid(), S_IRUSR | S_IWUSR);
    fs_logger2("clone", dest);
    
    unlink(src);
    free(dest);
}

static void copy_asoundrc(void) {
    char *src = RUN_ASOUNDRC_FILE;
    char *dest = NULL;
    if (asprintf(&dest, "%s/.asoundrc", cfg.homedir) == -1)
        errExit("asprintf");
    
    if (is_link(dest)) {
        fprintf(stderr, "Error: %s is a symbolic link\n", dest);
        free(dest);
        exit(1);
    }

    copy_file_as_user(src, dest, getuid(), getgid(), S_IRUSR | S_IWUSR);
    fs_logger2("clone", dest);

    unlink(src);
    free(dest);
}

void fs_private_homedir(void) {
    char *homedir = cfg.homedir;
    char *private_homedir = cfg.home_private;
    assert(homedir);
    assert(private_homedir);
    
    int xflag = store_xauthority();
    int aflag = store_asoundrc();
    
    uid_t u = getuid();
    gid_t g = getgid();
    struct stat s;
    if (stat(homedir, &s) == -1) {
        fprintf(stderr, "Error: cannot find user home directory\n");
        exit(1);
    }
    
    if (arg_debug)
        printf("Mount-bind %s on top of %s\n", private_homedir, homedir);
    if (mount(private_homedir, homedir, NULL, MS_NOSUID | MS_NODEV | MS_BIND | MS_REC, NULL) < 0)
        errExit("mount bind");
    fs_logger3("mount-bind", private_homedir, cfg.homedir);
    fs_logger2("whitelist", cfg.homedir);

    if (u != 0) {
        if (arg_debug)
            printf("Mounting a new /root directory\n");
        if (mount("tmpfs", "/root", "tmpfs", MS_NOSUID | MS_NODEV | MS_NOEXEC | MS_STRICTATIME | MS_REC,  "mode=700,gid=0") < 0)
            errExit("mounting home directory");
        fs_logger("tmpfs /root");
    }
    else {
        if (arg_debug)
            printf("Mounting a new /home directory\n");
        if (mount("tmpfs", "/home", "tmpfs", MS_NOSUID | MS_NODEV | MS_NOEXEC | MS_STRICTATIME | MS_REC,  "mode=755,gid=0") < 0)
            errExit("mounting home directory");
        fs_logger("tmpfs /home");
    }
    
    skel(homedir, u, g);
    if (xflag)
        copy_xauthority();
    if (aflag)
        copy_asoundrc();
}

void fs_private(void) {
    char *homedir = cfg.homedir;
    assert(homedir);
    uid_t u = getuid();
    gid_t g = getgid();

    int xflag = store_xauthority();
    int aflag = store_asoundrc();

    if (arg_debug)
        printf("Mounting a new /home directory\n");
    if (mount("tmpfs", "/home", "tmpfs", MS_NOSUID | MS_NODEV | MS_NOEXEC | MS_STRICTATIME | MS_REC,  "mode=755,gid=0") < 0)
        errExit("mounting home directory");
    fs_logger("tmpfs /home");

    if (arg_debug)
        printf("Mounting a new /root directory\n");
    if (mount("tmpfs", "/root", "tmpfs", MS_NOSUID | MS_NODEV | MS_NOEXEC | MS_STRICTATIME | MS_REC,  "mode=700,gid=0") < 0)
        errExit("mounting root directory");
    fs_logger("tmpfs /root");

    if (u != 0) {
        if (arg_debug)
            printf("Create a new user directory\n");
        if (mkdir(homedir, S_IRWXU) == -1) {
            if (mkpath_as_root(homedir) == -1)
                errExit("mkpath");
            if (mkdir(homedir, S_IRWXU) == -1)
                errExit("mkdir");
        }
        if (chown(homedir, u, g) < 0)
            errExit("chown");
        fs_logger2("mkdir", homedir);
    }
    
    skel(homedir, u, g);
    if (xflag)
        copy_xauthority();
    if (aflag)
        copy_asoundrc();
}

void fs_check_private_dir(void) {
    EUID_ASSERT();
    invalid_filename(cfg.home_private);
    
    char *tmp = expand_home(cfg.home_private, cfg.homedir);
    cfg.home_private = realpath(tmp, NULL);
    free(tmp);
    
    if (!cfg.home_private
     || !is_dir(cfg.home_private)
     || is_link(cfg.home_private)
     || strstr(cfg.home_private, "..")) {
        fprintf(stderr, "Error: invalid private directory\n");
        exit(1);
    }

    struct stat s2;
    int rv = stat(cfg.home_private, &s2);
    if (rv < 0) {
        fprintf(stderr, "Error: cannot find %s directory\n", cfg.home_private);
        exit(1);
    }

    struct stat s1;
    rv = stat(cfg.homedir, &s1);
    if (rv < 0) {
        fprintf(stderr, "Error: cannot find %s directory, full path name required\n", cfg.homedir);
        exit(1);
    }
    if (s1.st_uid != s2.st_uid) {
        printf("Error: --private directory should be owned by the current user\n");
        exit(1);
    }
}

#define PRIVATE_COPY_LIMIT (500 * 1024 *1024)
static int size_limit_reached = 0;
static unsigned file_cnt = 0;
static unsigned size_cnt = 0;
static char *check_dir_or_file(const char *name);

int fs_copydir(const char *path, const struct stat *st, int ftype, struct FTW *sftw) {
    (void) st;
    (void) sftw;
    if (size_limit_reached)
        return 0;

    struct stat s;
    char *dest = NULL;
    if (asprintf(&dest, "%s%s", RUN_HOME_DIR, path + strlen(cfg.homedir)) == -1)
        errExit("asprintf");

    if (stat(dest, &s) == 0) {
        free(dest);
        return 0;
    }
    
    if (stat(path, &s) != 0) {
        free(dest);
        return 0;
    }

    if (s.st_uid != firejail_uid || s.st_gid != firejail_gid) {
        free(dest);
        return 0;
    }

    if ((s.st_size + size_cnt) > PRIVATE_COPY_LIMIT) {
        size_limit_reached = 1;
        free(dest);
        return 0;
    }

    file_cnt++;
    size_cnt += s.st_size;

    if(ftype == FTW_F)
        copy_file(path, dest, firejail_uid, firejail_gid, s.st_mode);
    else if (ftype == FTW_D) {
        if (mkdir(dest, s.st_mode) == -1)
            errExit("mkdir");
        if (chmod(dest, s.st_mode) < 0) {
            fprintf(stderr, "Error: cannot change mode for %s\n", path);
            exit(1);
        }
        if (chown(dest, firejail_uid, firejail_gid) < 0) {
            fprintf(stderr, "Error: cannot change ownership for %s\n", path);
            exit(1);
        }
        
        fs_logger2("clone", path);
    }        
        
    free(dest);
    return(0);
}

static void duplicate(char *name) {
    char *fname = check_dir_or_file(name);

    if (arg_debug)
        printf("Private home: duplicating %s\n", fname);
    assert(strncmp(fname, cfg.homedir, strlen(cfg.homedir)) == 0);

    struct stat s;
    if (stat(fname, &s) == -1) {
        free(fname);
        return;
    }
    
    if(nftw(fname, fs_copydir, 1, FTW_PHYS) != 0) {
        fprintf(stderr, "Error: unable to copy template dir\n");
        exit(1);
    }
    fs_logger_print();    // save the current log

    free(fname);
}

static char *check_dir_or_file(const char *name) {
    assert(name);
    struct stat s;

    invalid_filename(name);

    if (arg_debug)
        printf("Private home: checking %s\n", name);

    char *fname = expand_home(name, cfg.homedir);
    if (!fname) {
        fprintf(stderr, "Error: file %s not found.\n", name);
        exit(1);
    }

    if (fname[0] != '/') {
        char* tmp;
        if (asprintf(&tmp, "%s/%s", cfg.homedir, fname) == -1)
            errExit("asprintf");
        free(fname);
        fname = tmp;
    }

    char *rname = realpath(fname, NULL);
    if (!rname) {
        fprintf(stderr, "Error: invalid file %s\n", name);
        exit(1);
    }
    if (strncmp(rname, cfg.homedir, strlen(cfg.homedir)) != 0) {
        fprintf(stderr, "Error: file %s is not in user home directory\n", name);
        exit(1);
    }
    
    if (strcmp(rname, cfg.homedir) == 0) {
        fprintf(stderr, "Error: invalid directory %s\n", rname);
        exit(1);
    }
    
    char *ptr = rname + strlen(cfg.homedir);
    if (*ptr == '\0') {
        fprintf(stderr, "Error: invalid file %s\n", name);
        exit(1);
    }
    ptr++;
    ptr = strchr(ptr, '/');
    if (ptr) {
        if (*ptr != '\0') {
            fprintf(stderr, "Error: only top files and directories in user home are allowed\n");
            exit(1);
        }
    }

    if (stat(fname, &s) == -1) {
        fprintf(stderr, "Error: file %s not found.\n", fname);
        exit(1);
    }

    uid_t uid = getuid();
    gid_t gid = getgid();
    if (s.st_uid != uid || s.st_gid != gid) {
        fprintf(stderr, "Error: only files or directories created by the current user are allowed.\n");
        exit(1);
    }

    if (S_ISDIR(s.st_mode) || S_ISREG(s.st_mode)) {
        free(fname);
        return rname;              // regular exit from the function
    }

    fprintf(stderr, "Error: invalid file type, %s.\n", fname);
    exit(1);
}

void fs_check_home_list(void) {
    if (strstr(cfg.home_private_keep, "..")) {
        fprintf(stderr, "Error: invalid private-home list\n");
        exit(1);
    }

    char *dlist = strdup(cfg.home_private_keep);
    if (!dlist)
        errExit("strdup");

    char *ptr = strtok(dlist, ",");
    char *tmp = check_dir_or_file(ptr);
    free(tmp);

    while ((ptr = strtok(NULL, ",")) != NULL) {
        tmp = check_dir_or_file(ptr);
        free(tmp);
    }

    free(dlist);
}

void fs_private_home_list(void) {
    char *homedir = cfg.homedir;
    char *private_list = cfg.home_private_keep;
    assert(homedir);
    assert(private_list);

    int xflag = store_xauthority();
    int aflag = store_asoundrc();

    uid_t u = firejail_uid;
    gid_t g = firejail_gid;
    struct stat s;
    if (stat(homedir, &s) == -1) {
        fprintf(stderr, "Error: cannot find user home directory\n");
        exit(1);
    }

    fs_build_mnt_dir();
    int rv = mkdir(RUN_HOME_DIR, 0755);
    if (rv == -1)
        errExit("mkdir");
    if (chown(RUN_HOME_DIR, u, g) < 0)
        errExit("chown");
    if (chmod(RUN_HOME_DIR, 0755) < 0)
        errExit("chmod");
    ASSERT_PERMS(RUN_HOME_DIR, u, g, 0755);

    fs_logger_print();    // save the current log

    pid_t child = fork();
    if (child < 0)
        errExit("fork");
    if (child == 0) {
        if (arg_debug)
            printf("Copying files in the new home:\n");

        if (setgroups(0, NULL) < 0)
            errExit("setgroups");
        if (setgid(getgid()) < 0)
            errExit("setgid/getgid");
        if (setuid(getuid()) < 0)
            errExit("setuid/getuid");

        char *dlist = strdup(cfg.home_private_keep);
        if (!dlist)
            errExit("strdup");
        
        char *ptr = strtok(dlist, ",");
        duplicate(ptr);
        while ((ptr = strtok(NULL, ",")) != NULL)
            duplicate(ptr);

        if (!arg_quiet) {
            if (size_limit_reached)
                fprintf(stderr, "Warning: private-home copy limit of %u MB reached, not all the files were copied\n", 
                    PRIVATE_COPY_LIMIT / (1024 *1024));
            else
                printf("Private home: %u files, total size %u bytes\n", file_cnt, size_cnt);
        }

        fs_logger_print();    // save the current log
        free(dlist);
        _exit(0);
    }
    waitpid(child, NULL, 0);

    if (arg_debug)
        printf("Mount-bind %s on top of %s\n", RUN_HOME_DIR, homedir);

    if (mount(RUN_HOME_DIR, homedir, NULL, MS_BIND|MS_REC, NULL) < 0)
        errExit("mount bind");

    if (u != 0) {
        if (arg_debug)
            printf("Mounting a new /root directory\n");
        if (mount("tmpfs", "/root", "tmpfs", MS_NOSUID | MS_NODEV | MS_STRICTATIME | MS_REC,  "mode=700,gid=0") < 0)
            errExit("mounting home directory");
    }
    else {
        if (arg_debug)
            printf("Mounting a new /home directory\n");
        if (mount("tmpfs", "/home", "tmpfs", MS_NOSUID | MS_NODEV | MS_STRICTATIME | MS_REC,  "mode=755,gid=0") < 0)
            errExit("mounting home directory");
    }

    skel(homedir, u, g);
    if (xflag)
        copy_xauthority();
    if (aflag)
        copy_asoundrc();
}
