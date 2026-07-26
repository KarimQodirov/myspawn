# myspawn — Process Execution, FD_CLOEXEC & Zombie Reaper Inspector

A low-level C system utility built from first principles (TLPI Chapters 26–28) to inspect process image replacement via `execvp`, file descriptor leakage protection (`FD_CLOEXEC`), and non-blocking zombie process reaping using async `SIGCHLD` handlers and `WNOHANG`.

---

## Technical Overview

`myspawn` explores advanced Linux process lifecycle controls:

1. **Program Execution (`execvp`)**: Demonstrates complete process address space replacement while inheriting process IDs, privileges, and file descriptor tables (TLPI Ch. 27).
2. **File Descriptor Leak Protection (`FD_CLOEXEC`)**: Verifies kernel-enforced descriptor closure during `exec` transitions to prevent privilege leaks to child programs (TLPI Ch. 27.4).
3. **Async Zombie Reaping (`SIGCHLD`, `WNOHANG`)**: Implements an asynchronous signal handler that cleans up terminated child processes in a loop using `waitpid(-1, &status, WNOHANG)`, preventing zombie accumulation without blocking the parent process (TLPI Ch. 26).

---

## File Structure

```
.
├── common.h       # POSIX and Linux kernel header inclusions
├── myspawn.c      # Core inspector logic (execvp, FD_CLOEXEC, SIGCHLD, WNOHANG)
└── README.md      # Documentation and execution instructions
```

---

## Building from Source

To compile `myspawn` with strict C11 compliance:

```bash
gcc -Wall -Wextra -std=c11 myspawn.c -o myspawn
```

---

## Detailed Usage Guide

### 1. Help Menu

To view available options:

```bash
./myspawn --help
```

---

### 2. Program Execution & FD_CLOEXEC Inspection (`exec`)

Execute any binary command inside a spawned child process:

```bash
./myspawn exec ls -la /tmp
```

**Sample Output:**

```text
==================================================
       PROGRAM EXECUTION & FD_CLOEXEC INSPECTOR
==================================================

Parent PID: 45102 | Opened FD: 3 with FD_CLOEXEC flag set.
Spawning child process to execute: 'ls'...

[CHILD PROCESS] PID: 45103 | Executing execvp('ls')...
FD 3 will be automatically closed by kernel during exec transition!

total 12
drwxrwxrwt  2 root root 4096 Jul 27 03:00 .
drwxr-xr-x 20 root root 4096 Jul 27 03:00 ..

[PARENT PROCESS] Child process execution completed.
  Child Exit Code: 0

==================================================
```

---

### 3. Non-blocking Zombie Reaper Demo (`reap`)

Run the asynchronous `SIGCHLD` handler demo:

```bash
./myspawn reap
```

**Sample Output:**

```text
==================================================
       ASYNC SIGCHLD & ZOMBIE REAPER INSPECTOR
==================================================

Parent PID: 45102 | Registered async SIGCHLD reaper handler.
Spawning 3 child processes with varying sleep intervals...

  [CHILD 1] PID: 45103 created (will sleep 1s)...
  [CHILD 2] PID: 45104 created (will sleep 2s)...
  [CHILD 3] PID: 45105 created (will sleep 3s)...

[PARENT PROCESS] Doing parallel main loop work without blocking...
Parent working... (step 1/5)

[SIGCHLD REAPER] Async Reaped Child PID: 45103 | Exit Status: 11
Parent working... (step 2/5)

[SIGCHLD REAPER] Async Reaped Child PID: 45104 | Exit Status: 12
Parent working... (step 3/5)

[SIGCHLD REAPER] Async Reaped Child PID: 45105 | Exit Status: 13
Parent working... (step 4/5)
Parent working... (step 5/5)

Parent main work completed cleanly.
==================================================
```

---

## Memory Audit & Verification

Verify zero memory leaks using Valgrind:

```bash
valgrind --leak-check=full ./myspawn reap
```

---

## Installation

To install `myspawn` globally on your system:

```bash
sudo cp myspawn /usr/local/bin/
```