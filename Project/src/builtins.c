#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "shell.h"
#include "vfs.h"
#include "monitor.h"

static char *history[500];
static int hcount = 0;
static char previous_dir[PATH_MAX] = "";

void add_history(const char *s) {
    if (hcount < 500)
        history[hcount++] = strdup(s);
}

int is_builtin(const char *s) {
    const char *b[] = {
        "cd", "pwd", "help", "history", "clear",
        "mkdir", "touch", "cat", "cp", "mv", "rm",
        "chmod", "jobs",
        "vls", "vcreate", "vwrite", "vread", "vdelete", "vinfo",
        "psmini", "priority", "exit",
        "grep", "sort", "uniq", "cut", "wc", "nl",
        "tail", "tr", "sed", "od", "split",
        NULL
    };

    for (int i = 0; b[i]; i++) {
        if (!strcmp(s, b[i]))
            return 1;
    }

    return 0;
}

void print_jobs(void);

int run_builtin(Command *c) {
    char **a = c->argv;

    if (!a[0])
        return 1;

    if (!strcmp(a[0], "exit"))
        exit(0);

    if (!strcmp(a[0], "cd")) {
        char current_dir[PATH_MAX];
        char target[PATH_MAX];
        const char *d = a[1];

        if (!getcwd(current_dir, sizeof(current_dir))) {
            perror("cd");
            return 1;
        }

        if (!d) {
            d = getenv("HOME");

            if (!d) {
                fprintf(stderr, "cd: HOME not set\n");
                return 1;
            }
        }

        if (!strcmp(d, "-")) {
            if (previous_dir[0] == '\0') {
                fprintf(stderr, "cd: OLDPWD not set\n");
                return 1;
            }

            d = previous_dir;
        }
        else if (d[0] == '~' &&
                 (d[1] == '/' || d[1] == '\0')) {
            const char *home = getenv("HOME");

            if (!home) {
                fprintf(stderr, "cd: HOME not set\n");
                return 1;
            }

            int n = snprintf(target, sizeof(target),
                             "%s%s", home, d + 1);

            if (n < 0 || n >= (int)sizeof(target)) {
                fprintf(stderr, "cd: path too long\n");
                return 1;
            }

            d = target;
        }

        if (chdir(d) < 0) {
            perror("cd");
            return 1;
        }

        strcpy(previous_dir, current_dir);

        if (a[1] && !strcmp(a[1], "-")) {
            char new_dir[PATH_MAX];

            if (getcwd(new_dir, sizeof(new_dir)))
                puts(new_dir);
        }

        return 1;
    }

    if (!strcmp(a[0], "pwd")) {
        char b[PATH_MAX];

        if (getcwd(b, sizeof b))
            puts(b);
        else
            perror("pwd");

        return 1;
    }

    if (!strcmp(a[0], "help")) {
        puts("MyShell Pro commands: cd pwd history help clear jobs");
        puts("Pipelines: command1 | command2");
        puts("Redirection: < > >>    Background: command &");
        puts("Utilities: mkdir touch cat cp mv rm chmod");
        puts("Monitoring: psmini [pid], priority PID [nice-value]");
        puts("Virtual filesystem: vls | vcreate NAME | vwrite NAME TEXT | vread NAME | vdelete NAME | vinfo NAME");
        puts("Text tools: grep sort uniq cut wc nl tail tr sed od split");
        puts("Run a script: ./myshell script.ms");

        return 1;
    }

    if (!strcmp(a[0], "history")) {
        for (int i = 0; i < hcount; i++)
            printf("%d  %s\n", i + 1, history[i]);

        return 1;
    }

    if (!strcmp(a[0], "clear")) {
        puts("\033[2J\033[H");
        return 1;
    }

    if (!strcmp(a[0], "jobs")) {
        print_jobs();
        return 1;
    }

    if (!strcmp(a[0], "vls") ||
        !strcmp(a[0], "vcreate") ||
        !strcmp(a[0], "vwrite") ||
        !strcmp(a[0], "vread") ||
        !strcmp(a[0], "vdelete") ||
        !strcmp(a[0], "vinfo")) {

        vfs_command(a);
        return 1;
    }

    if (!strcmp(a[0], "psmini") ||
        !strcmp(a[0], "priority")) {

        monitor_command(a);
        return 1;
    }

    if (!strcmp(a[0], "mkdir")) {
        if (!a[1])
            fprintf(stderr, "mkdir: missing operand\n");
        else if (mkdir(a[1], 0755) < 0)
            perror("mkdir");

        return 1;
    }

    if (!strcmp(a[0], "touch")) {
        if (!a[1]) {
            fprintf(stderr, "touch: missing operand\n");
        } else {
            int fd = open(a[1], O_CREAT | O_WRONLY, 0644);

            if (fd < 0)
                perror("touch");
            else
                close(fd);
        }

        return 1;
    }

    if (!strcmp(a[0], "cat")) {
        if (!a[1]) {
            char b[1024];
            ssize_t n;

            while ((n = read(0, b, sizeof b)) > 0)
                write(1, b, n);
        } else {
            int fd = open(a[1], O_RDONLY);

            if (fd < 0) {
                perror("cat");
            } else {
                char b[1024];
                ssize_t n;

                while ((n = read(fd, b, sizeof b)) > 0)
                    write(1, b, n);

                close(fd);
            }
        }

        return 1;
    }

    if (!strcmp(a[0], "cp") || !strcmp(a[0], "mv")) {
        if (!a[1] || !a[2]) {
            fprintf(stderr, "%s: source and destination required\n", a[0]);
            return 1;
        }

        if (!strcmp(a[0], "mv")) {
            if (rename(a[1], a[2]) < 0)
                perror("mv");
        } else {
            int x = open(a[1], O_RDONLY);
            int y = -1;

            if (x < 0) {
                perror("cp");
                return 1;
            }

            y = open(a[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);

            if (y < 0) {
                perror("cp");
            } else {
                char b[4096];
                ssize_t n;

                while ((n = read(x, b, sizeof b)) > 0) {
                    if (write(y, b, n) != n) {
                        perror("cp");
                        break;
                    }
                }

                close(y);
            }

            close(x);
        }

        return 1;
    }

    if (!strcmp(a[0], "rm")) {
        if (!a[1])
            fprintf(stderr, "rm: missing operand\n");
        else if (unlink(a[1]) < 0)
            perror("rm");

        return 1;
    }

    if (!strcmp(a[0], "chmod")) {
        if (!a[1] || !a[2]) {
            fprintf(stderr, "usage: chmod OCTAL FILE\n");
        } else {
            char *e;
            long m = strtol(a[1], &e, 8);

            if (*e || m < 0 || m > 0777)
                fprintf(stderr, "chmod: invalid mode\n");
            else if (chmod(a[2], (mode_t)m) < 0)
                perror("chmod");
        }

        return 1;
    }

    if (!strcmp(a[0], "grep") ||
        !strcmp(a[0], "sort") ||
        !strcmp(a[0], "uniq") ||
        !strcmp(a[0], "cut") ||
        !strcmp(a[0], "wc") ||
        !strcmp(a[0], "nl") ||
        !strcmp(a[0], "tail") ||
        !strcmp(a[0], "tr") ||
        !strcmp(a[0], "sed") ||
        !strcmp(a[0], "od") ||
        !strcmp(a[0], "split")) {

        return texttools_command(a);
    }

    return 0;
}
