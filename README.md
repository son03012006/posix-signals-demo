# Topic 19: Implement and Demo for Signals Handler: signal and sigaction (`blocked` and `unblocked signals`)

## 1. Introduction

This project demonstrates POSIX signal handling mechanisms and related process control techniques using the C programming language on **NetBSD 10.1**.

The project focuses on understanding how processes receive, block, handle, and respond to signals, as well as how parent processes manage child processes.

## 2. Project Structure

```text
posix-signals-demo/
├── docs/
│   └── demo_proc_sigchld.log
├── scripts/
│   └── run_demos.sh
├── src/
│   ├── Makefile
│   ├── demo_signal_vs_sigaction.c
│   ├── demo_block_pending.c
│   ├── demo_unblock_nested.c
│   ├── demo_proc_sigchld.c
│   └── controller.c
└── README.md
```

### Source Files

| File | Description |
|---|---|
| `demo_signal_vs_sigaction.c` | Compares `signal()` and `sigaction()`, demonstrates `SA_RESTART`, `EINTR`, and `SA_SIGINFO`. |
| `demo_block_pending.c` | Demonstrates signal blocking, pending signals, `sigpending()`, and `sigsuspend()`. |
| `demo_unblock_nested.c` | Demonstrates unblocked signals and nested signal handling using `SA_NODEFER`. |
| `demo_proc_sigchld.c` | Demonstrates `SIGCHLD`, child process management, `waitpid()`, and process groups. |
| `controller.c` | Sends signals to target processes using `kill()` and `sigqueue()`. |
| `Makefile` | Compiles all demonstration programs. |
| `run_demos.sh` | Builds the programs, runs the automatic demonstration, and displays manual testing instructions. |

## 3. Requirements

- Operating System: NetBSD 10.1
- Programming Language: C
- Standard: POSIX.1-2008
- Compiler: GCC or a compatible C compiler
- Build Tool: Make

## 4. Build

Navigate to the project directory and compile all programs:

```sh
cd src
make
```

To remove the generated executables:

```sh
make clean
```

## 5. Run

Return to the project root directory and execute the demonstration script:

```sh
cd ..
sh scripts/run_demos.sh
```

The script automatically builds all programs, runs the `SIGCHLD` demonstration, and displays commands for interactive demonstrations.

## 6. Demonstrations

### 6.1. Signal and Signal Handling

Program: `demo_signal_vs_sigaction.c`

This demonstration covers:

- Comparing the traditional `signal()` function with `sigaction()`.
- Using `SA_RESTART` to automatically restart certain interrupted system calls.
- Handling `EINTR` when a system call is interrupted by a signal.
- Using `SA_SIGINFO` to receive additional information about the signal sender.
- Sending signals with `kill()` and `sigqueue()`.

Run the program:

```sh
cd src
./demo_signal_vs_sigaction norestart
```

Other supported modes:

```sh
./demo_signal_vs_sigaction restart
./demo_signal_vs_sigaction legacy
./demo_signal_vs_sigaction siginfo
```

Use another terminal to send a signal:

```sh
./controller <PID> SIGUSR1
```

For the `siginfo` mode, send a signal with an integer value:

```sh
./controller <PID> sigqueue 108
```

Replace `<PID>` with the process ID displayed by the demonstration program.

### 6.2. Signal Blocking and Pending Signals

Program: `demo_block_pending.c`

This demonstration covers:

- Blocking and unblocking signals using `sigprocmask()`.
- Checking pending signals using `sigpending()`.
- Temporarily changing the signal mask using `sigsuspend()`.
- Understanding why `SIGKILL` and `SIGSTOP` cannot be caught, ignored, or blocked.

Run the program:

```sh
cd src
./demo_block_pending
```

While the program is running, use another terminal:

```sh
./controller <PID> SIGUSR1
./controller <PID> SIGUSR2
```

The program displays the pending signal status and demonstrates how blocked signals are handled after unblocking.

### 6.3. Unblocked and Nested Signal Handling

Program: `demo_unblock_nested.c`

This demonstration covers:

- Handling signals that are not blocked.
- Using `volatile sig_atomic_t` for signal-related state.
- Demonstrating nested signal handling with `SA_NODEFER`.

Run the program:

```sh
cd src
./demo_unblock_nested nest
```

While the program is running, send `SIGUSR1` multiple times from another terminal:

```sh
./controller <PID> SIGUSR1
```

Sending another `SIGUSR1` while the handler is executing demonstrates nested signal handling.

### 6.4. SIGCHLD and Process Groups

Program: `demo_proc_sigchld.c`

This demonstration covers:

- Creating child processes using `fork()`.
- Creating separate process groups using `setpgid()`.
- Handling child termination using `SIGCHLD`.
- Reaping terminated child processes using `waitpid()` with `WNOHANG`.
- Preserving and restoring `errno` in the signal handler.
- Displaying process IDs (PID), process group IDs (PGID), and session IDs (SID).

Run the program:

```sh
cd src
./demo_proc_sigchld
```

The parent process creates three child processes, monitors their termination, and collects their exit statuses.

## 7. Group Members

| No. | Full Name | Student ID |
|---|---|---|
| 1 | Nguyen Ngoc Son | 24IT232 |
| 2 | Luu Thi Huu Loi | 24IT148 |
| 3 | Tran Thi Thanh Nguyet | 24IT183 |
| 4 | Tran Le Quang Trong | 24IT288 |

## 8. University

**Vietnam-Korea University of Information and Communication Technology (VKU)**

The University of Danang
