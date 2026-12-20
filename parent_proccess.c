#define _POSIX_C_SOURCE 200809L
#include "shm_common.h"

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>

static int open_input(void)
{
    char *name = NULL;
    size_t size = 0;
    if (getline(&name, &size, stdin) < 0) {
        if (feof(stdin))
            fprintf(stderr, "Expected a file name\n");
        else
            perror("getline");
        free(name);
        return -1;
    }
    name[strcspn(name, "\r\n")] = '\0';
    int fd = open(name, O_RDONLY);
    if (fd < 0)
        perror(name);
    free(name);
    return fd;
}

static int open_output(void)
{
    char name[64];
    snprintf(name, sizeof(name), "/lab4_%ld", (long)getpid());
    int fd = shm_open(name, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd < 0) {
        perror("shm_open");
        return -1;
    }
    if (shm_unlink(name) < 0) {
        perror("shm_unlink");
        close_fd(fd);
        return -1;
    }
    return fd;
}

static void launch(int input, int output)
{
    if (dup2(input, STDIN_FILENO) < 0 || dup2(output, STDOUT_FILENO) < 0) {
        perror("dup2");
        _exit(1);
    }
    if (close_fd(input) < 0 || close_fd(output) < 0)
        _exit(1);
    execl("./child_proccess", "child_proccess", (char *)NULL);
    perror("execl");
    _exit(1);
}

static int show_results(int output)
{
    struct stat info;
    if (fstat(output, &info) < 0) {
        perror("fstat");
        return 1;
    }
    if (info.st_size == 0)
        return 0;

    size_t size = info.st_size;
    char *data = mmap(NULL, size, PROT_READ, MAP_SHARED, output, 0);
    if (data == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    int error = fwrite(data, 1, size, stdout) != size || fflush(stdout) == EOF;
    if (error)
        perror("stdout");
    if (unmap(data, size) < 0)
        error = 1;
    return error;
}

int main(void)
{
    int input = open_input();
    if (input < 0)
        return 1;
    int output = open_output();
    if (output < 0) {
        close_fd(input);
        return 1;
    }

    pid_t child = fork();
    if (child == 0)
        launch(input, output);
    if (child < 0) {
        perror("fork");
        close_fd(input);
        close_fd(output);
        return 1;
    }

    fprintf(stderr, "Parent PID: %ld, child PID: %ld\n", (long)getpid(), (long)child);
    int error = close_fd(input) < 0;
    int status;
    pid_t result;
    do {
        result = waitpid(child, &status, 0);
    } while (result < 0 && errno == EINTR);

    if (result < 0) {
        perror("waitpid");
        error = 1;
    } else if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "Child process failed\n");
        error = 1;
    } else if (show_results(output) != 0) {
        error = 1;
    }

    if (close_fd(output) < 0)
        error = 1;
    return error;
}
