CC = gcc
CFLAGS = -Wall -Wextra -pthread -Iinclude -O2
SRC = src/main.c src/queue.c src/thread_pool.c src/task.c src/logger.c src/utils.c
OUT = thread_pool

.PHONY: all clean

all:
	$(CC) $(CFLAGS) $(SRC) -o $(OUT)

clean:
	rm -f $(OUT) log.txt