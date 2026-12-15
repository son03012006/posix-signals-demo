
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Bien dem so lan xu ly tung loai tin hieu
// sig_atomic_t dam bao thao tac doc/ghi an toan khi bi ngat boi signal
static volatile sig_atomic_t handled_usr1 = 0;
static volatile sig_atomic_t handled_usr2 = 0;

// Ham xu ly tin hieu SIGUSR1
static void on_sigusr1(int signo) {
    (void)signo;

    // Luu errno de tranh lam thay doi gia tri errno cua chuong trinh chinh
    int saved_errno = errno;

    handled_usr1++;

    // Ghi thong bao khi SIGUSR1 duoc xu ly
    const char msg[] = "  -> [Handler] Da xu ly SIGUSR1\n";
    (void)write(STDOUT_FILENO, msg, sizeof(msg) - 1);

    errno = saved_errno;
}

// Ham xu ly tin hieu SIGUSR2
static void on_sigusr2(int signo) {
    (void)signo;

    // Luu errno truoc khi thuc hien xu ly
    int saved_errno = errno;

    handled_usr2++;

    // Ghi thong bao khi SIGUSR2 duoc xu ly
    const char msg[] = "  -> [Handler] Da xu ly SIGUSR2\n";
    (void)write(STDOUT_FILENO, msg, sizeof(msg) - 1);

    errno = saved_errno;
}

// Kiem tra cac tin hieu dang o trang thai pending
static void print_pending(const char *tag) {
    sigset_t pend;

    // Lay tap hop cac tin hieu dang cho xu ly
    if (sigpending(&pend) == -1) {
        perror("sigpending");
        return;
    }

    // Hien thi trang thai pending cua SIGUSR1 va SIGUSR2
    printf("[%s] Pending: SIGUSR1=%d, SIGUSR2=%d\n",
           tag,
           sigismember(&pend, SIGUSR1),
           sigismember(&pend, SIGUSR2));
    fflush(stdout);
}

// Thu nghiem tinh chat khong the BLOCK hoac thay doi cach xu ly
// cua SIGKILL va SIGSTOP
static void test_uncatchable(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));

    // Thu dat hanh dong bo qua tin hieu
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);

    printf("--- Thu voi SIGKILL / SIGSTOP ---\n");

    // Thu bo qua SIGKILL bang sigaction()
    if (sigaction(SIGKILL, &sa, NULL) == -1)
        printf("sigaction(SIGKILL, SIG_IGN) that bai: %s\n", strerror(errno));

    // Thu bo qua SIGSTOP bang sigaction()
    if (sigaction(SIGSTOP, &sa, NULL) == -1)
        printf("sigaction(SIGSTOP, SIG_IGN) that bai: %s\n", strerror(errno));

    // Thu bo qua SIGKILL bang signal()
    if (signal(SIGKILL, SIG_IGN) == SIG_ERR)
        printf("signal(SIGKILL, SIG_IGN) that bai: %s\n", strerror(errno));

    // Thu bo qua SIGSTOP bang signal()
    if (signal(SIGSTOP, SIG_IGN) == SIG_ERR)
        printf("signal(SIGSTOP, SIG_IGN) that bai: %s\n", strerror(errno));

    sigset_t s, cur;
    sigemptyset(&s);

    // Them SIGKILL va SIGSTOP vao tap tin hieu can BLOCK
    sigaddset(&s, SIGKILL);
    sigaddset(&s, SIGSTOP);

    // Thu BLOCK hai tin hieu bang sigprocmask()
    if (sigprocmask(SIG_BLOCK, &s, NULL) == -1) {
        perror("sigprocmask SIG_BLOCK");
        return;
    }

    // Lay tap tin hieu hien tai cua tien trinh
    if (sigprocmask(SIG_BLOCK, NULL, &cur) == -1) {
        perror("sigprocmask get mask");
        return;
    }

    // Hien thi ket qua kiem tra
    printf("sigprocmask(SIG_BLOCK, {SIGKILL,SIGSTOP}) thanh cong\n");
    printf("Sau khi BLOCK: SIGKILL=%d, SIGSTOP=%d\n",
           sigismember(&cur, SIGKILL),
           sigismember(&cur, SIGSTOP));

    printf("Hai tin hieu SIGKILL va SIGSTOP khong the bi BLOCK.\n");
    printf("--------------------------------\n");
    fflush(stdout);
}

int main(void) {
    // Hien thi PID de tien trinh khac co the gui tin hieu den
    printf("PID = %d\n", (int)getpid());

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    // Dang ky ham xu ly cho SIGUSR1
    sa.sa_handler = on_sigusr1;
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("sigaction SIGUSR1");
        return 1;
    }

    // Dang ky ham xu ly cho SIGUSR2
    sa.sa_handler = on_sigusr2;
    if (sigaction(SIGUSR2, &sa, NULL) == -1) {
        perror("sigaction SIGUSR2");
        return 1;
    }

    // Kiem tra tinh chat dac biet cua SIGKILL va SIGSTOP
    test_uncatchable();

    sigset_t block_set, old_set, wait_mask;
    sigemptyset(&block_set);

    // Them SIGUSR1 va SIGUSR2 vao tap tin hieu can chan
    sigaddset(&block_set, SIGUSR1);
    sigaddset(&block_set, SIGUSR2);

    // BLOCK hai tin hieu va luu lai tap tin hieu truoc do
    if (sigprocmask(SIG_BLOCK, &block_set, &old_set) == -1) {
        perror("sigprocmask SIG_BLOCK");
        return 1;
    }

    printf("Da BLOCK SIGUSR1 va SIGUSR2 trong 15 giay.\n");
    fflush(stdout);

    // Cho 15 giay va kiem tra trang thai pending sau moi giay
    for (int i = 1; i <= 15; i++) {
        sleep(1);
        print_pending("Dang block");
    }

    // Chuan bi tap tin hieu cho sigsuspend()
    // SIGUSR1 duoc mo, SIGUSR2 van bi BLOCK
    printf("Het 15 giay. sigsuspend(): chi mo SIGUSR1, SIGUSR2 van bi BLOCK...\n");
    fflush(stdout);

    wait_mask = old_set;
    sigaddset(&wait_mask, SIGUSR2);
    sigdelset(&wait_mask, SIGUSR1);

    // Tam thoi ap dung wait_mask va cho den khi nhan SIGUSR1
    while (!handled_usr1) {
        if (sigsuspend(&wait_mask) == -1 && errno != EINTR) {
            perror("sigsuspend");
            return 1;
        }
    }

    printf("Da nhan SIGUSR1. sigsuspend() ket thuc.\n");

    // Kiem tra cac tin hieu van dang pending sau sigsuspend()
    print_pending("Sau sigsuspend");

    printf("Go BLOCK cho ca SIGUSR1 va SIGUSR2...\n");
    fflush(stdout);

    // UNBLOCK ca SIGUSR1 va SIGUSR2
    if (sigprocmask(SIG_UNBLOCK, &block_set, NULL) == -1) {
        perror("sigprocmask SIG_UNBLOCK");
        return 1;
    }

    // Cho handler xu ly cac tin hieu con dang pending
    sleep(1);

    // Kiem tra trang thai pending sau khi UNBLOCK
    print_pending("Sau khi UNBLOCK");

    // Hien thi tong so lan xu ly moi loai tin hieu
    printf("Tong so lan xu ly: SIGUSR1=%d, SIGUSR2=%d\n",
           (int)handled_usr1, (int)handled_usr2);

    return 0;
}
