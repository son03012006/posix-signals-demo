
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Bien luu tin hieu SIGUSR1 da nhan
static volatile sig_atomic_t got_sigusr1 = 0;

// Ham xu ly SIGUSR1 su dung signal()
static void legacy_handler(int signo) {
    got_sigusr1 = signo;

    // Ghi thong bao khi nhan duoc tin hieu
    const char msg[] = "[legacy signal()] Nhan SIGUSR1\n";
    (void)write(STDOUT_FILENO, msg, sizeof(msg) - 1);
}

// Ham xu ly SIGUSR1 su dung sigaction()
static void simple_sa_handler(int signo) {
    got_sigusr1 = signo;

    // Ghi thong bao khi nhan duoc tin hieu
    const char msg[] = "[sigaction handler] Nhan SIGUSR1\n";
    (void)write(STDOUT_FILENO, msg, sizeof(msg) - 1);
}

// Ham ghi chuoi ra dau ra chuan bang write()
static void put_str(const char *s) {
    size_t n = 0;

    // Dem so ky tu cua chuoi
    while (s[n]) n++;

    // Ghi chuoi ra man hinh
    (void)write(STDOUT_FILENO, s, n);
}

// Ham chuyen so nguyen thanh chuoi va ghi ra man hinh
static void put_int(long v) {
    char buf[24];
    int i = (int)sizeof(buf);

    // Xu ly gia tri am va duong
    unsigned long u = (v < 0) ? 0UL - (unsigned long)v : (unsigned long)v;

    // Chuyen tung chu so thanh ky tu
    do {
        buf[--i] = (char)('0' + u % 10);
        u /= 10;
    } while (u);

    // Them dau tru neu gia tri la so am
    if (v < 0) buf[--i] = '-';

    // Ghi ket qua ra man hinh
    (void)write(STDOUT_FILENO, buf + i, sizeof(buf) - (size_t)i);
}

// Ham xu ly tin hieu voi tuy chon SA_SIGINFO
static void siginfo_handler(int signo, siginfo_t *info, void *ucontext) {
    (void)ucontext;

    // Luu errno de khoi phuc sau khi xu ly tin hieu
    int saved_errno = errno;

    // Hien thi ma tin hieu
    put_str("[SA_SIGINFO] signo=");
    put_int(signo);

    // Hien thi PID cua tien trinh gui tin hieu
    put_str(", sender_pid=");
    put_int((long)info->si_pid);

    // Hien thi UID cua tien trinh gui tin hieu
    put_str(", sender_uid=");
    put_int((long)info->si_uid);

    // Hien thi ma nguon phat sinh tin hieu
    put_str(", si_code=");
    put_int(info->si_code);

    // Hien thi gia tri du lieu gui kem
    put_str(", val=");
    put_int(info->si_value.sival_int);

    put_str("\n");

    // Khoi phuc errno ban dau
    errno = saved_errno;
}

int main(int argc, char *argv[]) {
    // Lay che do chay tu tham so dong lenh
    // Neu khong co tham so thi mac dinh su dung restart
    const char *mode = (argc > 1) ? argv[1] : "restart";

    // Hien thi PID va che do dang chay
    printf("PID = %d | Mode = %s\n", (int)getpid(), mode);
    fflush(stdout);

    // Dang ky ham xu ly bang signal()
    if (strcmp(mode, "legacy") == 0) {
        if (signal(SIGUSR1, legacy_handler) == SIG_ERR) {
            perror("signal");
            return 1;
        }

    // Dang ky ham xu ly bang sigaction() voi SA_SIGINFO
    } else if (strcmp(mode, "siginfo") == 0) {
        struct sigaction sa;
        memset(&sa, 0, sizeof(sa));

        // Su dung ham xu ly co ba tham so
        sa.sa_sigaction = siginfo_handler;
        sigemptyset(&sa.sa_mask);

        // Bat che do cung cap thong tin chi tiet ve tin hieu
        sa.sa_flags = SA_SIGINFO;

        if (sigaction(SIGUSR1, &sa, NULL) == -1) {
            perror("sigaction");
            return 1;
        }

    // Dang ky ham xu ly bang sigaction() thong thuong
    } else {
        struct sigaction sa;
        memset(&sa, 0, sizeof(sa));

        sa.sa_handler = simple_sa_handler;
        sigemptyset(&sa.sa_mask);

        // Bat SA_RESTART neu mode la restart
        // Neu khong thi loi goi read() co the bi gian doan boi tin hieu
        sa.sa_flags = (strcmp(mode, "restart") == 0) ? SA_RESTART : 0;

        if (sigaction(SIGUSR1, &sa, NULL) == -1) {
            perror("sigaction");
            return 1;
        }
    }

    // Che do siginfo: cho nhan tin hieu va hien thi thong tin nguon gui
    if (strcmp(mode, "siginfo") == 0) {
        printf("Dang cho sigqueue/kill gui SIGUSR1... (Ctrl+C de thoat)\n");

        // Cho tin hieu lien tuc
        for (;;) {
            pause();
        }
    }

    // Thong bao chuong trinh sap thuc hien read()
    printf("Dang goi read(STDIN_FILENO, ...) - hay gui SIGUSR1 tu terminal khac!\n");
    fflush(stdout);

    char input[128];

    // Doc du lieu tu ban phim
    // Khi nhan SIGUSR1, read() co the bi gian doan hoac tu dong khoi dong lai
    ssize_t n = read(STDIN_FILENO, input, sizeof(input) - 1);

    if (n < 0) {
        // Kiem tra loi EINTR khi read() bi gian doan boi tin hieu
        if (errno == EINTR) {
            printf("read() bi ngat boi tin hieu -> errno = EINTR (khong tu restart)\n");
        } else {
            perror("read");
        }
    } else {
        // Them ky tu ket thuc chuoi va hien thi du lieu doc duoc
        input[n] = '\0';
        printf("read() hoan tat thanh cong, doc duoc: %s", input);
    }

    // Hien thi tin hieu da nhan truoc khi ket thuc
    printf("Ket thuc chuong trinh (got_sigusr1 = %d).\n", (int)got_sigusr1);

    return 0;
}
