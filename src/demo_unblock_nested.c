
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// Ham xu ly tin hieu SIGUSR1
static void on_sigusr1(int signo) {
    (void)signo;

    // Luu errno de khoi phuc sau khi xu ly tin hieu
    int saved_errno = errno;

    const char enter_msg[] = "  -> [Handler] ENTER SIGUSR1\n";
    const char exit_msg[] = "  -> [Handler] EXIT SIGUSR1\n";

    // Hien thi khi bat dau vao ham xu ly tin hieu
    (void)write(STDOUT_FILENO, enter_msg, sizeof(enter_msg) - 1);

    // Khoi tao thoi gian tam dung la 3 giay
    struct timespec remaining;
    remaining.tv_sec = 3;
    remaining.tv_nsec = 0;

    // Tam dung trong 3 giay
    // Neu bi gian doan boi tin hieu thi tiep tuc voi thoi gian con lai
    while (nanosleep(&remaining, &remaining) == -1) {
        if (errno != EINTR)
            break;
    }

    // Hien thi khi ket thuc ham xu ly tin hieu
    (void)write(STDOUT_FILENO, exit_msg, sizeof(exit_msg) - 1);

    // Khoi phuc errno ban dau
    errno = saved_errno;
}

int main(void) {
    struct sigaction sa;

    // Khoi tao cau truc sigaction
    memset(&sa, 0, sizeof(sa));

    // Gan ham xu ly cho SIGUSR1
    sa.sa_handler = on_sigusr1;

    // Khoi tao tap tin hieu khong bi chan them
    sa.sa_mask = sigemptyset(&sa.sa_mask);

    // Bat SA_NODEFER de khong tu dong BLOCK SIGUSR1
    // khi ham xu ly SIGUSR1 dang duoc thuc thi
    sa.sa_flags = SA_NODEFER;

    // Dang ky ham xu ly SIGUSR1
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("sigaction");
        return 1;
    }

    // Hien thi PID de tien trinh khac co the gui tin hieu
    printf("PID = %d\n", (int)getpid());
    printf("Dang cho SIGUSR1. SA_NODEFER duoc bat.\n");
    printf("Gui SIGUSR1 nhieu lan trong luc handler dang chay de quan sat xu ly long nhau.\n");
    fflush(stdout);

    // Cho tin hieu SIGUSR1
    // pause() tam dung tien trinh cho den khi co tin hieu
    for (;;) {
        pause();
    }

    return 0;
}
