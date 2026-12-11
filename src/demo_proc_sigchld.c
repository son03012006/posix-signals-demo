#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define CHILD_COUNT 3

static volatile sig_atomic_t reaped_children = 0;

static void put_str(const char *s) {
    size_t n = 0;

    while (s[n])
        n++;

    (void)write(STDOUT_FILENO, s, n);
}

static void put_int(long v) {
    char buf[24];
    int i = (int)sizeof(buf);
    unsigned long u = (v < 0)
        ? 0UL - (unsigned long)v
        : (unsigned long)v;

    do {
        buf[--i] = (char)('0' + u % 10);
        u /= 10;
    } while (u);

    if (v < 0)
        buf[--i] = '-';

    (void)write(STDOUT_FILENO, buf + i, sizeof(buf) - (size_t)i);
}

static void on_sigchld(int signo) {
    (void)signo;

    int saved_errno = errno;
    pid_t pid;
    int status;

    for (;;) {
        pid = waitpid(-1, &status, WNOHANG);

        if (pid > 0) {
            reaped_children++;

            put_str("  -> [SIGCHLD] Thu gom child PID=");
            put_int((long)pid);
            put_str(" (exit=");

            put_int(WIFEXITED(status) ? WEXITSTATUS(status) : -1);

            put_str(")\n");
        } else if (pid == -1 && errno == EINTR) {
            continue;
        } else {
            break;
        }
    }

    errno = saved_errno;
}

static void wait_one_second(void) {
    unsigned int remaining = 1;

    while (remaining > 0)
        remaining = sleep(remaining);
}

static void cleanup_children(pid_t pids[], int count) {
    int status;

    for (int i = 0; i < count; i++) {
        pid_t result;

        do {
            result = waitpid(pids[i], &status, 0);
        } while (result == -1 && errno == EINTR);

        if (result == -1 && errno != ECHILD)
            perror("waitpid cleanup");
    }
}

int main(void) {
    pid_t child_pids[CHILD_COUNT];
    int created = 0;

    printf("Parent PID=%d, PGID=%d, SID=%d\n",
           (int)getpid(), (int)getpgrp(), (int)getsid(0));
    fflush(stdout);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));

    sa.sa_handler = on_sigchld;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;

    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        perror("sigaction SIGCHLD");
        return 1;
    }

    for (int i = 1; i <= CHILD_COUNT; i++) {
        pid_t child = fork();

        if (child < 0) {
            perror("fork");
            cleanup_children(child_pids, created);
            return 1;
        }

        if (child == 0) {
            if (setpgid(0, 0) == -1) {
                perror("setpgid");
                _exit(1);
            }

            printf("  [Child #%d] PID=%d, PGID=%d - chay %ds roi thoat\n",
                   i, (int)getpid(), (int)getpgrp(), i);
            fflush(stdout);

            sleep((unsigned int)i);
            _exit(10 + i);
        }

        child_pids[created++] = child;
    }

    int elapsed = 0;

    while (reaped_children < created) {
        elapsed++;

        printf("[Parent %ds] Dang cho/lam viec... da thu gom %d/%d con\n",
               elapsed, (int)reaped_children, created);
        fflush(stdout);

        wait_one_second();
    }

    printf("Hoan tat demo SIGCHLD & Process Group. Tong con da thu gom = %d\n",
           (int)reaped_children);

    return 0;
}

