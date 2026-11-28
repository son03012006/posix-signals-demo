#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Cach dung:\n");
        fprintf(stderr, "  %s <target_pid> <SIGUSR1|SIGUSR2|SIGINT|SIGTERM>\n", argv[0]);
        fprintf(stderr, "  %s <target_pid> sigqueue <int_value>\n", argv[0]);
        return 1;
    }

    pid_t pid = (pid_t)atoi(argv[1]);
    if (pid <= 0) {
        fprintf(stderr, "PID khong hop le.\n");
        return 1;
    }

    if (strcmp(argv[2], "sigqueue") == 0) {
        if (argc < 4) {
            fprintf(stderr, "Thieu <int_value> cho sigqueue.\n");
            return 1;
        }
        union sigval val;
        val.sival_int = atoi(argv[3]);
        if (sigqueue(pid, SIGUSR1, val) == -1) {
            perror("sigqueue");
            return 1;
        }
        printf("Da gui SIGUSR1 (sigqueue val=%d) tu PID %d toi PID %d\n",
               val.sival_int, (int)getpid(), (int)pid);
        return 0;
    }

    int sig = SIGUSR1;
    if (strcmp(argv[2], "SIGUSR2") == 0) sig = SIGUSR2;
    else if (strcmp(argv[2], "SIGINT") == 0) sig = SIGINT;
    else if (strcmp(argv[2], "SIGTERM") == 0) sig = SIGTERM;
    else if (strcmp(argv[2], "SIGUSR1") != 0) {
        fprintf(stderr, "Tin hieu chua ho tro: %s\n", argv[2]);
        return 1;
    }

    if (kill(pid, sig) == -1) {
        perror("kill");
        return 1;
    }
    printf("Da gui tin hieu %d tu PID %d toi PID %d\n", sig, (int)getpid(), (int)pid);
    return 0;
}
