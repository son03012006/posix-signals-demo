
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// Ham xu ly tin hieu SIGUSR1
static void on_sigusr1(int signo) {
    (void)signo; // Khong su dung tham so signo
    int saved_errno = errno; // Luu errno de khoi phuc sau khi xu ly

    // Khai bao thong bao khi bat dau va ket thuc handler
    const char enter_msg[] = "  -> [Handler] ENTER SIGUSR1\n";
    const char exit_msg[] = "  -> [Handler] EXIT SIGUSR1\n";

    // In thong bao khi handler bat dau
    (void)write(STDOUT_FILENO, enter_msg, sizeof(enter_msg) - 1);

    // Thiet lap thoi gian tam dung la 3 giay
    struct timespec remaining;
    remaining.tv_sec = 3;
    remaining.tv_nsec = 0;

    // Tam dung trong 3 giay, tiep tuc neu bi ngat boi tin hieu khac
    while (nanosleep(&remaining, &remaining) == -1) {
        if (errno != EINTR)
            break; // Thoat neu loi khong phai do tin hieu ngat
    }

    // In thong bao khi handler ket thuc
    (void)write(STDOUT_FILENO, exit_msg, sizeof(exit_msg) - 1);

    errno = saved_errno; // Khoi phuc gia tri errno ban dau
}

int main(void) {
    struct sigaction sa; // Khai bao cau truc cau hinh xu ly tin hieu

    memset(&sa, 0, sizeof(sa)); // Khoi tao cac truong ve 0
    sa.sa_handler = on_sigusr1; // Gan ham xu ly SIGUSR1
    sigemptyset(&sa.sa_mask); // Khong chan them tin hieu nao trong handler
    sa.sa_flags = SA_NODEFER; // Cho phep SIGUSR1 tiep tuc ngat chinh handler cua no

    // Dang ky ham xu ly cho tin hieu SIGUSR1
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("sigaction"); // In loi neu dang ky that bai
        return 1;
    }

    // Hien thi PID de terminal khac co the gui tin hieu
    printf("PID = %d\n", (int)getpid());
    printf("Dang cho SIGUSR1. SA_NODEFER duoc bat.\n");
    printf("Gui SIGUSR1 nhieu lan trong luc handler dang chay de quan sat xu ly long nhau.\n");
    fflush(stdout); // Day du lieu ra man hinh ngay lap tuc

    // Cho tin hieu vo han
    for (;;) {
        pause(); // Tam dung tien trinh cho den khi co tin hieu
    }

    return 0;
}
