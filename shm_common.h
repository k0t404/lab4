#ifndef SHM_COMMON_H
#define SHM_COMMON_H

#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

static inline int close_fd(int fd)
{
    if (close(fd) == -1) {
        perror("close");
        return -1;
    }
    return 0;
}

static inline int unmap(void *data, size_t size)
{
    if (munmap(data, size) == -1) {
        perror("munmap");
        return -1;
    }
    return 0;
}

#endif
