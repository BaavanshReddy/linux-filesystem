CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g
SRCDIR = src
SRCS = $(SRCDIR)/main.c $(SRCDIR)/fs.c $(SRCDIR)/inode.c $(SRCDIR)/dir.c $(SRCDIR)/file.c $(SRCDIR)/perm.c $(SRCDIR)/serial.c
TARGET = filesystem

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $^

asan: $(SRCS)
	$(CC) $(CFLAGS) -fsanitize=address,undefined -o filesystem_asan $^

clean:
	rm -f $(TARGET) filesystem_asan *.fs

.PHONY: all asan clean
