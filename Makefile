CC = gcc
CFLAGS = -Wall -Wextra

build:
	$(CC) $(CFLAGS) server.c -o server

run: build
	./server

clean:
	rm -f server
