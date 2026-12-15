
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// So luong tien trinh con duoc tao
#define CHILD_COUNT 3

// Bien dem so tien trinh con da duoc thu gom
static volatile sig_atomic_t reaped_children = 0;

// Ham ghi chuoi ra man hinh bang write()
static void put_str(const char *s) {
    size_t n = 0;

    // Dem so ky tu cua chuoi
    while (s[n])
        n++;

    // Ghi chuoi ra dau ra chuan
    (void)write(STDOUT_FILENO, s, n);
}

// Ham chuyen so nguyen sang chuoi va ghi ra man hinh
static void put_int(long v) {
    char buf[24];
    int i = (int)sizeof(buf);

    // Xu ly ca so duong va so am
    unsigned long u = (v < 0)
        ? 0UL - (unsigned long)v
        : (unsigned long)v;

    // Chuyen tung chu so thanh ky tu
    do {
        buf[--i] = (char)('0' + u % 10);
        u /= 10;
    } while (u);

    // Them dau tru neu la so am
    if (v < 0)
        buf[--i] = '-';

    // Ghi ket qua ra man hinh
    (void)write(STDOUT_FILENO, buf + i, sizeof(buf) - (size_t)i);
}

// Ham xu ly tin hieu SIGCHLD khi tien trinh con thay doi trang thai
static void on_sigchld(int signo) {
    (void)signo;

    // Luu errno de tranh lam thay doi gia tri errno ban dau
    int saved_errno = errno;
    pid_t pid;
    int status;

    // Lap de thu gom tat ca tien trinh con da ket thuc
    for (;;) {
        // WNOHANG giup waitpid khong bi block neu chua co child ket thuc
        pid = waitpid(-1, &status, WNOHANG);

        if (pid > 0) {
            // Tang so luong tien trinh con da thu gom
            reaped_children++;

            // Hien thi PID va ma thoat cua tien trinh con
            put_str("  -> [SIGCHLD] Thu gom child PID=");
            put_int((long)pid);
            put_str(" (exit=");

            // Lay ma thoat neu child ket thuc binh thuong
            put_int(WIFEXITED(status) ? WEXITSTATUS(status) : -1);

            put_str(")\n");
        } else if (pid == -1 && errno == EINTR) {
            // Thu lai neu waitpid bi gian doan boi tin hieu
            continue;
        } else {
            // Khong con tien trinh con nao can thu gom
            break;
        }
    }

    // Khoi phuc errno ban dau
    errno = saved_errno;
}

// Ham cho mot giay va xu ly truong hop sleep bi gian doan
static void wait_one_second(void) {
    unsigned int remaining = 1;

    while (remaining > 0)
        remaining = sleep(remaining);
}

// Ham thu gom cac tien trinh con khi chuong trinh gap loi
static void cleanup_children(pid_t pids[], int count) {
    int status;

    for (int i = 0; i < count; i++) {
        pid_t result;

        // Cho tung tien trinh con ket thuc
        do {
            result = waitpid(pids[i], &status, 0);
        } while (result == -1 && errno == EINTR);

        // Bao loi neu khong thu gom duoc tien trinh con
        if (result == -1 && errno != ECHILD)
            perror("waitpid cleanup");
    }
}

int main(void) {
    // Mang luu PID cua cac tien trinh con
    pid_t child_pids[CHILD_COUNT];
    int created = 0;

    // Hien thi thong tin cua tien trinh cha
    printf("Parent PID=%d, PGID=%d, SID=%d\n",
           (int)getpid(), (int)getpgrp(), (int)getsid(0));
    fflush(stdout);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));

    // Dang ky ham xu ly tin hieu SIGCHLD
    sa.sa_handler = on_sigchld;
    sigemptyset(&sa.sa_mask);

    // SA_RESTART cho phep mot so loi goi he thong tu dong tiep tuc
    // sau khi bi gian doan boi tin hieu
    sa.sa_flags = SA_RESTART;

    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        perror("sigaction SIGCHLD");
        return 1;
    }

    // Tao 3 tien trinh con bang fork()
    for (int i = 1; i <= CHILD_COUNT; i++) {
        pid_t child = fork();

        if (child < 0) {
            // Xu ly loi neu khong tao duoc tien trinh con
            perror("fork");
            cleanup_children(child_pids, created);
            return 1;
        }

        if (child == 0) {
            // Tien trinh con tu tao Process Group rieng
            if (setpgid(0, 0) == -1) {
                perror("setpgid");
                _exit(1);
            }

            // Hien thi thong tin cua tien trinh con
            printf("  [Child #%d] PID=%d, PGID=%d - chay %ds roi thoat\n",
                   i, (int)getpid(), (int)getpgrp(), i);
            fflush(stdout);

            // Moi tien trinh con cho mot khoang thoi gian khac nhau
            sleep((unsigned int)i);

            // Ket thuc tien trinh con va tra ma thoat
            _exit(10 + i);
        }

        // Tien trinh cha luu PID cua tien trinh con
        child_pids[created++] = child;
    }

    int elapsed = 0;

    // Tien trinh cha tiep tuc hoat dong cho den khi thu gom het cac child
    while (reaped_children < created) {
        elapsed++;

        // Hien thi tien do thu gom tien trinh con
        printf("[Parent %ds] Dang cho/lam viec... da thu gom %d/%d con\n",
               elapsed, (int)reaped_children, created);
        fflush(stdout);

        // Cho mot giay truoc khi kiem tra lai
        wait_one_second();
    }

    // Thong bao hoan tat chuong trinh minh hoa
    printf("Hoan tat demo SIGCHLD & Process Group. Tong con da thu gom = %d\n",
           (int)reaped_children);

    return 0;
}
