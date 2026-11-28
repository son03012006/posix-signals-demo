#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t got_sigusr1 = 0;

static void legacy_handler(int signo) {
    got_sigusr1 = signo;
    const char msg[] = "[legacy signal()] Nhan SIGUSR1\n";
    (void)write(STDOUT_FILENO, msg, sizeof(msg) - 1);
}

static void simple_sa_handler(int signo) {
    got_sigusr1 = signo;
    const char msg[] = "[sigaction handler] Nhan SIGUSR1\n";
    (void)write(STDOUT_FILENO, msg, sizeof(msg) - 1);
}

static void siginfo_handler(int signo, siginfo_t *info, void *ucontext) {
    (void)ucontext;
    char buf[256];
    int len = snprintf(buf, sizeof(buf),
                       "[SA_SIGINFO] signo=%d, sender_pid=%d, sender_uid=%u, si_code=%d, val=%d\n",
                       signo,
                       (int)info->si_pid,
                       (unsigned int)info->si_uid,
                       info->si_code,
                       info->si_value.sival_int);
    if (len > 0) {
        (void)write(STDOUT_FILENO, buf, (size_t)len);
    }
}

int main(int argc, char *argv[]) {
    const char *mode = (argc > 1) ? argv[1] : "restart";
    printf("PID = %d | Mode = %s\n", (int)getpid(), mode);
    fflush(stdout);

    if (strcmp(mode, "legacy") == 0) {
        if (signal(SIGUSR1, legacy_handler) == SIG_ERR) {
            perror("signal");
            return 1;
        }
    } else if (strcmp(mode, "siginfo") == 0) {
        struct sigaction sa;
        memset(&sa, 0, sizeof(sa));
        sa.sa_sigaction = siginfo_handler;
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = SA_SIGINFO;
        if (sigaction(SIGUSR1, &sa, NULL) == -1) {
            perror("sigaction");
            return 1;
        }
    } else {
        struct sigaction sa;
        memset(&sa, 0, sizeof(sa));
        sa.sa_handler = simple_sa_handler;
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = (strcmp(mode, "restart") == 0) ? SA_RESTART : 0;
        if (sigaction(SIGUSR1, &sa, NULL) == -1) {
            perror("sigaction");
            return 1;
        }
    }

    if (strcmp(mode, "siginfo") == 0) {
        printf("Dang cho sigqueue/kill gui SIGUSR1... (Ctrl+C de thoat)\n");
        for (;;) {
            pause();
        }
    }

    printf("Dang goi read(STDIN_FILENO, ...) - hay gui SIGUSR1 tu terminal khac!\n");
    fflush(stdout);

    char input[128];
    ssize_t n = read(STDIN_FILENO, input, sizeof(input) - 1);
    if (n < 0) {
        if (errno == EINTR) {
            printf("read() bi ngat boi tin hieu -> errno = EINTR (khong tu restart)\n");
        } else {
            perror("read");
        }
    } else {
        input[n] = '\0';
        printf("read() hoan tat thanh cong, doc duoc: %s", input);
    }

    printf("Ket thuc chuong trinh (got_sigusr1 = %d).\n", (int)got_sigusr1);
    return 0;
}
