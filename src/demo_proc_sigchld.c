#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t reaped_children = 0;

static void put_str(const char *s) {
    size_t n = 0;
    while (s[n]) n++;
    (void)write(STDOUT_FILENO, s, n);
}

static void put_int(long v) {
    char buf[24];
    int i = (int)sizeof(buf);
    unsigned long u = (v < 0) ? 0UL - (unsigned long)v : (unsigned long)v;
    do {
        buf[--i] = (char)('0' + u % 10);
        u /= 10;
    } while (u);
    if (v < 0) buf[--i] = '-';
    (void)write(STDOUT_FILENO, buf + i, sizeof(buf) - (size_t)i);
}

static void on_sigchld(int signo) {
    (void)signo;
    int saved_errno = errno;
    pid_t pid;
    int status;

    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        reaped_children++;
        put_str("  -> [SIGCHLD] Thu gom child PID=");
        put_int((long)pid);
        put_str(" (exit=");
        put_int(WIFEXITED(status) ? WEXITSTATUS(status) : -1);
        put_str(")\n");
    }
    errno = saved_errno;
}

int main(void) {
    pid_t pid = getpid();
    printf("Parent PID=%d, PGID=%d, SID=%d\n",
           (int)pid, (int)getpgrp(), (int)getsid(0));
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

    for (int i = 1; i <= 3; i++) {
        pid_t child = fork();
        if (child < 0) {
            perror("fork");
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
    }

    for (int sec = 1; sec <= 5; sec++) {
        printf("[Parent %ds] Dang cho/lam viec... da thu gom %d con\n",
               sec, (int)reaped_children);
        fflush(stdout);
        sleep(1);
    }

    printf("Hoan tat demo SIGCHLD & Process Group. Tong con da thu gom = %d\n",
           (int)reaped_children);
    return 0;
}
