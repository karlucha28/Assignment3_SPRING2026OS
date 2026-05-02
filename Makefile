CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2

all: parent child1

parent: parent.c
	$(CC) $(CFLAGS) -o $@ $<

child1: child1.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f parent child1
