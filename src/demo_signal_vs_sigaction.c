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

static void siginfo_handler(int signo, siginfo_t *info, void *ucontext) {
    (void)ucontext;
    int saved_errno = errno;
    put_str("[SA_SIGINFO] signo=");
    put_int(signo);
    put_str(", sender_pid=");
    put_int((long)info->si_pid);
    put_str(", sender_uid=");
    put_int((long)info->si_uid);
    put_str(", si_code=");
    put_int(info->si_code);
    put_str(", val=");
    put_int(info->si_value.sival_int);
    put_str("\n");
    errno = saved_errno;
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
