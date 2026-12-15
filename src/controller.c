
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Chuyen chuoi sang kieu long va kiem tra tinh hop le
static int parse_long(const char *str, long *value) {
    char *end;
    long result;

    errno = 0;
    result = strtol(str, &end, 10);

    // Kiem tra loi tran so, chuoi rong hoac ky tu khong hop le
    if (errno == ERANGE || end == str || *end != '\0')
        return -1;

    *value = result;
    return 0;
}

int main(int argc, char *argv[]) {
    long pid_value;
    pid_t pid;

    // Kiem tra so luong tham so dau vao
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

    // Kiem tra PID nhan tin hieu
    if (parse_long(argv[1], &pid_value) == -1 || pid_value <= 0) {
        fprintf(stderr, "PID khong hop le.\n");
        return 1;
    }

    // Chuyen PID sang kieu pid_t
    pid = (pid_t)pid_value;

    // Kiem tra PID co nam trong gioi han cho phep hay khong
    if (pid <= 0 || (long)pid != pid_value) {
        fprintf(stderr, "PID vuot qua gioi han cho phep.\n");
        return 1;
    }

    // Neu tham so la sigqueue thi gui SIGUSR1 kem gia tri int
    if (strcmp(argv[2], "sigqueue") == 0) {
        long int_value;
        union sigval val;

        // Kiem tra so luong tham so
        if (argc != 4) {
            fprintf(stderr, "Cach dung: %s <target_pid> sigqueue <int_value>\n",
                    argv[0]);
            return 1;
        }

        // Kiem tra gia tri gui kem co nam trong gioi han int
        if (parse_long(argv[3], &int_value) == -1 ||
            int_value < INT_MIN || int_value > INT_MAX) {
            fprintf(stderr, "Gia tri int_value khong hop le.\n");
            return 1;
        }

        // Gan gia tri vao union sigval
        val.sival_int = (int)int_value;

        // Gui SIGUSR1 kem gia tri den tien trinh dich
        if (sigqueue(pid, SIGUSR1, val) == -1) {
            perror("sigqueue");
            return 1;
        }

        // Hien thi thong tin gui tin hieu thanh cong
        printf("Da gui SIGUSR1 (sigqueue val=%d) tu PID %d toi PID %d\n",
               val.sival_int, (int)getpid(), (int)pid);
        return 0;
    }

    // Dam bao lenh gui tin hieu thong thuong co dung 3 tham so
    if (argc != 3) {
        fprintf(stderr, "Thua tham so.\n");
        return 1;
    }

    int sig;

    // Xac dinh loai tin hieu can gui
    if (strcmp(argv[2], "SIGUSR1") == 0)
        sig = SIGUSR1;
    else if (strcmp(argv[2], "SIGUSR2") == 0)
        sig = SIGUSR2;
    else if (strcmp(argv[2], "SIGINT") == 0)
        sig = SIGINT;
    else if (strcmp(argv[2], "SIGTERM") == 0)
        sig = SIGTERM;
    else {
        // Bao loi neu tin hieu khong duoc ho tro
        fprintf(stderr, "Tin hieu chua ho tro: %s\n", argv[2]);
        return 1;
    }

    // Gui tin hieu den PID dich bang ham kill()
    if (kill(pid, sig) == -1) {
        perror("kill");
        return 1;
    }

    // Hien thi thong tin sau khi gui tin hieu thanh cong
    printf("Da gui tin hieu %d tu PID %d toi PID %d\n",
           sig, (int)getpid(), (int)pid);

    return 0;
}
