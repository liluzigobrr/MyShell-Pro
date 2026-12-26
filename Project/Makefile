CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -g -Iinclude
SRC = src/main.c src/parser.c src/builtins.c src/vfs.c src/monitor.c src/executor.c src/script.c src/texttools.c
TARGET = myshell

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)

test: $(TARGET)
	bash tests/test.sh

.PHONY: all clean test
