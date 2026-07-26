#define _GNU_SOURCE
#include "common.h"

void print_usage(const char *prog_name) {
    printf("Usage: %s exec <command> [args...] - Replace child process image via execvp & demo FD_CLOEXEC\n", prog_name);
    printf("       %s reap                     - Non-blocking SIGCHLD handler & zombie process reaper\n", prog_name);
    printf("       %s --help                   - Display this help menu and exit\n\n", prog_name);
    printf("Process Execution & Zombie Reaper Inspector built on POSIX standards (TLPI Ch. 26-28).\n\n");
    printf("Options:\n");
    printf("  --help    display this help menu and exit\n");
}

/* ----------------------------------------------------
 * Async-Safe SIGCHLD Handler for Non-Blocking Reaping
 * (TLPI Ch. 26.1.3 & Ch. 21.1)
 * ---------------------------------------------------- */
static void sigchld_reaper_handler(int sig) {
    (void)sig;
    int saved_errno = errno;
    int status;
    pid_t pid;

    /* Reap ALL terminated child processes non-blockingly using WNOHANG */
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        char msg[128];
        int len = snprintf(msg, sizeof(msg),
                           "\n[SIGCHLD REAPER] Async Reaped Child PID: %d | Exit Status: %d\n",
                           pid, WEXITSTATUS(status));
        if (len > 0) {
            (void)write(STDOUT_FILENO, msg, len);
        }
    }

    errno = saved_errno;
}

/* ----------------------------------------------------
 * Module 1: Program Execution (execvp) & FD_CLOEXEC
 * ---------------------------------------------------- */
static int run_exec_demo(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Error: Missing command argument for 'exec'\n");
        print_usage(argv[0]);
        return 1;
    }

    printf("==================================================\n");
    printf("       PROGRAM EXECUTION & FD_CLOEXEC INSPECTOR\n");
    printf("==================================================\n\n");

    /* Create a dummy file descriptor to test FD_CLOEXEC flag (TLPI Ch. 27.4) */
    int fd = open("/dev/null", O_RDONLY);
    if (fd == -1) {
        perror("Failed to open /dev/null");
        return 1;
    }

    /* Set FD_CLOEXEC (Close-On-Exec) flag on the descriptor */
    int flags = fcntl(fd, F_GETFD);
    if (flags != -1) {
        fcntl(fd, F_SETFD, flags | FD_CLOEXEC);
    }

    printf("Parent PID: %d | Opened FD: %d with FD_CLOEXEC flag set.\n", getpid(), fd);
    printf("Spawning child process to execute: '%s'...\n\n", argv[2]);

    pid_t pid = fork();
    if (pid == -1) {
        perror("Failed to fork process");
        close(fd);
        return 1;
    }

    if (pid == 0) {
        /* Child Process Context */
        printf("[CHILD PROCESS] PID: %d | Executing execvp('%s')...\n", getpid(), argv[2]);
        printf("FD %d will be automatically closed by kernel during exec transition!\n\n", fd);

        /* execvp replaces current process image completely (TLPI Ch. 27.2) */
        execvp(argv[2], &argv[2]);

        /* execvp returns ONLY if an error occurred */
        perror("execvp failed");
        _exit(127);
    } else {
        /* Parent Process Context */
        int status;
        waitpid(pid, &status, 0);

        printf("[PARENT PROCESS] Child process execution completed.\n");
        if (WIFEXITED(status)) {
            printf("  Child Exit Code: %d\n", WEXITSTATUS(status));
        }
        close(fd);
    }

    printf("\n==================================================\n");
    return 0;
}

/* ----------------------------------------------------
 * Module 2: Non-blocking SIGCHLD Zombie Reaper
 * ---------------------------------------------------- */
static int run_reap_demo(void) {
    printf("==================================================\n");
    printf("       ASYNC SIGCHLD & ZOMBIE REAPER INSPECTOR\n");
    printf("==================================================\n\n");

    /* 1. Register SIGCHLD handler via sigaction (TLPI Ch. 26.1.3) */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigchld_reaper_handler;
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigemptyset(&sa.sa_mask);

    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        perror("Failed to set SIGCHLD sigaction");
        return 1;
    }

    printf("Parent PID: %d | Registered async SIGCHLD reaper handler.\n", getpid());
    printf("Spawning 3 child processes with varying sleep intervals...\n\n");

    /* 2. Spawn 3 child processes with different runtimes */
    for (int i = 1; i <= 3; i++) {
        pid_t pid = fork();
        if (pid == -1) {
            perror("Failed to fork child");
            return 1;
        }

        if (pid == 0) {
            /* Child execution */
            int sleep_time = i;
            printf("  [CHILD %d] PID: %d created (will sleep %ds)...\n", i, getpid(), sleep_time);
            sleep(sleep_time);
            _exit(10 + i); /* Exit with codes 11, 12, 13 */
        }
    }

    /* 3. Parent does busy work without blocking on wait() */
    printf("\n[PARENT PROCESS] Doing parallel main loop work without blocking...\n");
    for (int step = 1; step <= 5; step++) {
        printf("Parent working... (step %d/5)\n", step);
        sleep(1);
    }

    printf("\nParent main work completed cleanly.\n");
    printf("==================================================\n");
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        print_usage(argv[0]);
        return 0;
    }

    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "exec") == 0) {
        return run_exec_demo(argc, argv);
    } else if (strcmp(argv[1], "reap") == 0) {
        return run_reap_demo();
    } else {
        fprintf(stderr, "Unknown subcommand: %s\n", argv[1]);
        print_usage(argv[0]);
        return 1;
    }
}