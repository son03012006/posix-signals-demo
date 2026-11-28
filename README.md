CE2037 - Topic 19: POSIX Signal Handling (`signal` and `sigaction`)

This project is developed for the **CE2037 - System Programming** course at **Vietnam-Korea University of Information and Communication Technology (VKU)**.

The project demonstrates POSIX signal handling mechanisms and related process control techniques on **NetBSD 10.1**.

## Project Structure

- `src/Makefile`: Builds POSIX-compliant C programs using `-Wall -Wextra -O2 -D_POSIX_C_SOURCE=200809L`.
- `src/demo_signal_vs_sigaction.c`: Compares `signal()` and `sigaction()`, demonstrates `SA_RESTART` (`EINTR`), and uses `SA_SIGINFO` (`siginfo_t`).
- `src/demo_block_pending.c`: Demonstrates signal blocking and unblocking (`sigprocmask`), pending signals (`sigpending`), waiting for signals (`sigsuspend`), and the limitations of `SIGKILL` and `SIGSTOP`.
- `src/demo_unblock_nested.c`: Demonstrates unblocked signals, `volatile sig_atomic_t`, and nested signal handling with `SA_NODEFER`.
- `src/demo_proc_sigchld.c`: Handles `SIGCHLD`, reaps child processes using `waitpid(..., WNOHANG)`, preserves and restores `errno`, and demonstrates process groups and sessions (`setpgid`, `getpgrp`, `getsid`).
- `src/controller.c`: Sends signals using `kill()` and `sigqueue()`.
- `scripts/run_demos.sh`: Builds and runs demonstration scenarios and saves logs in `docs/`.

## Requirements

- Operating System: NetBSD 10.1
- Programming Language: C
- Standard: POSIX.1-2008
- Build Tools: GCC and Make

## Build

Navigate to the source directory and compile the programs:

```bash
cd src
make
```

## Run

Return to the project root directory and run the demonstration script:

```bash
cd ..
sh scripts/run_demos.sh
```

## Group Members

| No. | Full Name | Student ID |
|---|---|---|
| 1 | Nguyen Ngoc Son | 24IT232 |
| 2 | Luu Thi Huu Loi | 24IT148 |
| 3 | Tran Thi Thanh Nguyet | 24IT183 |
| 4 | Tran Le Quang Trong | 24IT288 |

## University

Vietnam-Korea University of Information and Communication Technology (VKU)

The University of Danang

