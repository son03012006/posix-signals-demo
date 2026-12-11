#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t handled_usr1 = 0;
static volatile sig_atomic_t handled_usr2 = 0;

static void on_sigusr1(int signo) {
    (void)signo;
    int saved_errno = errno;
    handled_usr1++;
    const char msg[] = "  -> [Handler] Da xu ly SIGUSR1\n";
    (void)write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    errno = saved_errno;
}

static void on_sigusr2(int signo) {
    (void)signo;
    int saved_errno = errno;
    handled_usr2++;
    const char msg[] = "  -> [Handler] Da xu ly SIGUSR2\n";
    (void)write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    errno = saved_errno;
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

static void test_uncatchable(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);

    printf("--- Thu voi SIGKILL / SIGSTOP ---\n");
    if (sigaction(SIGKILL, &sa, NULL) == -1)
        printf("sigaction(SIGKILL, SIG_IGN) that bai: %s\n", strerror(errno));
    if (sigaction(SIGSTOP, &sa, NULL) == -1)
        printf("sigaction(SIGSTOP, SIG_IGN) that bai: %s\n", strerror(errno));
    if (signal(SIGKILL, SIG_IGN) == SIG_ERR)
        printf("signal(SIGKILL, SIG_IGN) that bai: %s\n", strerror(errno));
    if (signal(SIGSTOP, SIG_IGN) == SIG_ERR)
        printf("signal(SIGSTOP, SIG_IGN) that bai: %s\n", strerror(errno));

    sigset_t s, cur;
    sigemptyset(&s);
    sigaddset(&s, SIGKILL);
    sigaddset(&s, SIGSTOP);
    int r = sigprocmask(SIG_BLOCK, &s, NULL);
    if (r == -1) {
        perror("sigprocmask SIG_BLOCK");
        return;
    }
    if (sigprocmask(SIG_BLOCK, NULL, &cur) == -1) {
        perror("sigprocmask get mask");
        return;
    }
    printf("sigprocmask(SIG_BLOCK, {SIGKILL,SIGSTOP}) tra ve %d (khong bao loi)\n", r);
    printf("Sau khi BLOCK: SIGKILL=%d, SIGSTOP=%d\n",
           sigismember(&cur, SIGKILL), sigismember(&cur, SIGSTOP));
    printf("Hai tin hieu SIGKILL va SIGSTOP khong the bi BLOCK (he thong lang le bo qua).\n");
    printf("--------------------------------\n");
    fflush(stdout);
}

int main(void) {
    printf("PID = %d\n", (int)getpid());

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sa.sa_handler = on_sigusr1;
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("sigaction SIGUSR1");
        return 1;
    }
    sa.sa_handler = on_sigusr2;
    if (sigaction(SIGUSR2, &sa, NULL) == -1) {
        perror("sigaction SIGUSR2");
        return 1;
    }

    test_uncatchable();

    sigset_t block_set, old_set, wait_mask;
    sigemptyset(&block_set);
    sigaddset(&block_set, SIGUSR1);
    sigaddset(&block_set, SIGUSR2);

    if (sigprocmask(SIG_BLOCK, &block_set, &old_set) == -1) {
        perror("sigprocmask SIG_BLOCK");
        return 1;
    }
    printf("Da BLOCK SIGUSR1 va SIGUSR2 trong 15 giay. Hay gui SIGUSR1 va/hoac SIGUSR2 ngay bay gio!\n");
    fflush(stdout);

    for (int i = 1; i <= 15; i++) {
        sleep(1);
        print_pending("Dang block");
    }

    printf("Het 15 giay. sigsuspend(): chi mo SIGUSR1, SIGUSR2 van bi BLOCK...\n");
    printf("(Neu SIGUSR1 da pending, no duoc giao ngay; neu chua, hay gui SIGUSR1 de danh thuc.)\n");
    fflush(stdout);

    wait_mask = old_set;
    sigaddset(&wait_mask, SIGUSR2);
    sigdelset(&wait_mask, SIGUSR1);
    if (sigsuspend(&wait_mask) == -1 && errno != EINTR) {
        perror("sigsuspend");
    }
    printf("sigsuspend() da tra ve (mask goc BLOCK duoc khoi phuc).\n");
    print_pending("Sau sigsuspend");

    printf("Go BLOCK cho ca SIGUSR1 va SIGUSR2 (SIG_UNBLOCK)...\n");
    fflush(stdout);
    if (sigprocmask(SIG_UNBLOCK, &block_set, NULL) == -1) {
        perror("sigprocmask SIG_UNBLOCK");
        return 1;
    }

    sleep(1);
    print_pending("Sau khi UNBLOCK");
    printf("Tong so lan xu ly: SIGUSR1=%d, SIGUSR2=%d\n",
           (int)handled_usr1, (int)handled_usr2);
    return 0;
}
