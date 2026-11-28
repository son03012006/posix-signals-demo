#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t depth = 0;

static void nested_handler(int signo) {
    (void)signo;
    depth++;
    char buf[128];
    int len = snprintf(buf, sizeof(buf),
                       "  -> Vao handler (depth=%d), ngu 3s... (gui them SIGUSR1 de test long)\n",
                       (int)depth);
    if (len > 0) {
        (void)write(STDOUT_FILENO, buf, (size_t)len);
    }

    sleep(3);

    len = snprintf(buf, sizeof(buf), "  <- Thoat handler (depth=%d)\n", (int)depth);
    if (len > 0) {
        (void)write(STDOUT_FILENO, buf, (size_t)len);
    }
    depth--;
}

int main(int argc, char *argv[]) {
    int allow_nest = (argc > 1 && strcmp(argv[1], "nest") == 0);
    printf("PID = %d | SA_NODEFER (long tin hieu) = %s\n",
           (int)getpid(), allow_nest ? "BAT" : "TAT");
    fflush(stdout);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = nested_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = allow_nest ? SA_NODEFER : 0;

    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("sigaction");
        return 1;
    }

    for (int sec = 1; sec <= 15; sec++) {
        printf("[%02ds] Tien trinh dang chay binh thuong (unblocked SIGUSR1)...\n", sec);
        fflush(stdout);
        sleep(1);
    }

    printf("Hoan tat demo unblocked/nested.\n");
    return 0;
}
