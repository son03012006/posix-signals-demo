#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static void on_sigusr1(int signo) {
    (void)signo;
    int saved_errno = errno;

    const char enter_msg[] = "  -> [Handler] ENTER SIGUSR1\n";
    const char exit_msg[] = "  -> [Handler] EXIT SIGUSR1\n";

    (void)write(STDOUT_FILENO, enter_msg, sizeof(enter_msg) - 1);

    struct timespec remaining;
    remaining.tv_sec = 3;
    remaining.tv_nsec = 0;

    while (nanosleep(&remaining, &remaining) == -1) {
        if (errno != EINTR)
            break;
    }

    (void)write(STDOUT_FILENO, exit_msg, sizeof(exit_msg) - 1);

    errno = saved_errno;
}

int main(void) {
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_sigusr1;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_NODEFER;

    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("sigaction");
        return 1;
    }

    printf("PID = %d\n", (int)getpid());
    printf("Dang cho SIGUSR1. SA_NODEFER duoc bat.\n");
    printf("Gui SIGUSR1 nhieu lan trong luc handler dang chay de quan sat xu ly long nhau.\n");
    fflush(stdout);

    for (;;) {
        pause();
    }

    return 0;
}

