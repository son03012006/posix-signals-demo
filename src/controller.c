#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int parse_long(const char *str, long *value) {
    char *end;
    long result;

    errno = 0;
    result = strtol(str, &end, 10);

    if (errno == ERANGE || end == str || *end != '\0')
        return -1;

    *value = result;
    return 0;
}

int main(int argc, char *argv[]) {
    long pid_value;
    pid_t pid;

    if (argc < 3) {
        fprintf(stderr, "Cach dung:\n");
        fprintf(stderr,
                "  %s <target_pid> <SIGUSR1|SIGUSR2|SIGINT|SIGTERM>\n",
                argv[0]);
        fprintf(stderr,
                "  %s <target_pid> sigqueue <int_value>\n",
                argv[0]);
        return 1;
    }

    if (parse_long(argv[1], &pid_value) == -1 || pid_value <= 0) {
        fprintf(stderr, "PID khong hop le.\n");
        return 1;
    }

    pid = (pid_t)pid_value;

    if (pid <= 0 || (long)pid != pid_value) {
        fprintf(stderr, "PID vuot qua gioi han cho phep.\n");
        return 1;
    }

    if (strcmp(argv[2], "sigqueue") == 0) {
        long int_value;
        union sigval val;

        if (argc != 4) {
            fprintf(stderr, "Cach dung: %s <target_pid> sigqueue <int_value>\n",
                    argv[0]);
            return 1;
        }

        if (parse_long(argv[3], &int_value) == -1 ||
            int_value < INT_MIN || int_value > INT_MAX) {
            fprintf(stderr, "Gia tri int_value khong hop le.\n");
            return 1;
        }

        val.sival_int = (int)int_value;

        if (sigqueue(pid, SIGUSR1, val) == -1) {
            perror("sigqueue");
            return 1;
        }

        printf("Da gui SIGUSR1 (sigqueue val=%d) tu PID %d toi PID %d\n",
               val.sival_int, (int)getpid(), (int)pid);
        return 0;
    }

    if (argc != 3) {
        fprintf(stderr, "Thua tham so.\n");
        return 1;
    }

    int sig;

    if (strcmp(argv[2], "SIGUSR1") == 0)
        sig = SIGUSR1;
    else if (strcmp(argv[2], "SIGUSR2") == 0)
        sig = SIGUSR2;
    else if (strcmp(argv[2], "SIGINT") == 0)
        sig = SIGINT;
    else if (strcmp(argv[2], "SIGTERM") == 0)
        sig = SIGTERM;
    else {
        fprintf(stderr, "Tin hieu chua ho tro: %s\n", argv[2]);
        return 1;
    }

    if (kill(pid, sig) == -1) {
        perror("kill");
        return 1;
    }

    printf("Da gui tin hieu %d tu PID %d toi PID %d\n",
           sig, (int)getpid(), (int)pid);

    return 0;
}

