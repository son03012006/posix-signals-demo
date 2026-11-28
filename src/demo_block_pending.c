#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t handled_usr1 = 0;

static void on_sigusr1(int signo) {
    (void)signo;
    handled_usr1++;
    const char msg[] = "  -> [Handler] Da xu ly SIGUSR1 (unblocked / sigsuspend)\n";
    (void)write(STDOUT_FILENO, msg, sizeof(msg) - 1);
}

static void print_pending(const char *tag) {
    sigset_t pend;
    if (sigpending(&pend) == -1) {
        perror("sigpending");
        return;
    }
    printf("[%s] Pending: SIGUSR1=%d, SIGUSR2=%d\n",
           tag,
           sigismember(&pend, SIGUSR1),
           sigismember(&pend, SIGUSR2));
    fflush(stdout);
}

int main(void) {
    printf("PID = %d\n", (int)getpid());

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_sigusr1;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("sigaction SIGUSR1");
        return 1;
    }

    if (signal(SIGKILL, SIG_IGN) == SIG_ERR) {
        printf("Kernel khong cho phep signal(SIGKILL, ...): %s\n", strerror(errno));
    }
    if (signal(SIGSTOP, SIG_IGN) == SIG_ERR) {
        printf("Kernel khong cho phep signal(SIGSTOP, ...): %s\n", strerror(errno));
    }

    sigset_t block_set, old_set, wait_mask;
    sigemptyset(&block_set);
    sigaddset(&block_set, SIGUSR1);
    sigaddset(&block_set, SIGUSR2);

    if (sigprocmask(SIG_BLOCK, &block_set, &old_set) == -1) {
        perror("sigprocmask SIG_BLOCK");
        return 1;
    }
    printf("Da BLOCK SIGUSR1 va SIGUSR2 trong 6 giay. Hay gui SIGUSR1 & SIGUSR2 ngay bay gio!\n");
    fflush(stdout);

    for (int i = 1; i <= 6; i++) {
        sleep(1);
        print_pending("Dang block");
    }

    printf("Het 6 giay. Dung sigsuspend() de mo tam thoi SIGUSR1 va doi 1 tin hieu...\n");
    fflush(stdout);
    wait_mask = old_set;
    if (sigsuspend(&wait_mask) == -1 && errno != EINTR) {
        perror("sigsuspend");
    }

    print_pending("Sau sigsuspend");

    printf("Go BLOCK cho ca SIGUSR1 va SIGUSR2 (SIG_UNBLOCK)...\n");
    fflush(stdout);
    if (sigprocmask(SIG_UNBLOCK, &block_set, NULL) == -1) {
        perror("sigprocmask SIG_UNBLOCK");
        return 1;
    }

    sleep(1);
    print_pending("Sau khi UNBLOCK");
    printf("Tong so lan SIGUSR1 duoc xu ly = %d\n", (int)handled_usr1);
    return 0;
}
