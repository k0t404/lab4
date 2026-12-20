CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic

all: parent_proccess child_proccess

parent_proccess: parent_proccess.c shm_common.h
	$(CC) $(CFLAGS) parent_proccess.c -o $@ -lrt

child_proccess: child_proccess.c shm_common.h
	$(CC) $(CFLAGS) child_proccess.c -o $@

clean:
	rm -f parent_proccess child_proccess

.PHONY: all clean
