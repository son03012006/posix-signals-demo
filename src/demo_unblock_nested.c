#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t depth = 0;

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

static void nested_handler(int signo) {
    (void)signo;
    int saved_errno = errno;
    depth++;
    put_str("  -> Vao handler (depth=");
    put_int(depth);
    put_str("), ngu 3s... (gui them SIGUSR1 de test long)\n");

    sleep(3);

    put_str("  <- Thoat handler (depth=");
    put_int(depth);
    put_str(")\n");
    depth--;
    errno = saved_errno;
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
