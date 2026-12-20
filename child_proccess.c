#define _POSIX_C_SOURCE 200809L
#include "shm_common.h"

#include <stdlib.h>

static char *grow(char *data, size_t *capacity)
{
    if (data != MAP_FAILED && unmap(data, *capacity) < 0)
        return MAP_FAILED;
    *capacity = *capacity ? *capacity * 2 : 4096;
    if (ftruncate(STDOUT_FILENO, *capacity) < 0) {
        perror("ftruncate");
        return MAP_FAILED;
    }
    data = mmap(NULL, *capacity, PROT_READ | PROT_WRITE,
                MAP_SHARED, STDOUT_FILENO, 0);
    if (data == MAP_FAILED)
        perror("mmap");
    return data;
}

int main(void)
{
    char *line = NULL;
    size_t line_size = 0;
    char *data = MAP_FAILED;
    size_t used = 0, capacity = 0;
    int error = 1;

    while (getline(&line, &line_size, stdin) != -1) {
        long long sum = 0;
        char *p = line;
        char *end;
        for (;;) {
            long value = strtol(p, &end, 10);
            if (end == p)
                break;
            sum += value;
            p = end;
        }
        if (p == line)
            continue;

        if (capacity - used < 32) {
            data = grow(data, &capacity);
            if (data == MAP_FAILED)
                goto done;
        }
        int n = snprintf(data + used, capacity - used, "%lld\n", sum);
        if (n < 0) {
            perror("snprintf");
            goto done;
        }
        used += n;
    }

    if (!feof(stdin)) {
        perror("getline");
        goto done;
    }
    if (ftruncate(STDOUT_FILENO, used) < 0) {
        perror("ftruncate");
        goto done;
    }
    error = 0;

done:
    free(line);
    if (data != MAP_FAILED && unmap(data, capacity) < 0)
        error = 1;
    return error;
}
