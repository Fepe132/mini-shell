CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -O2
SRC     = src/main.c src/parser.c
BIN     = mini-shell

all: $(BIN)

$(BIN): $(SRC) src/parser.h
	$(CC) $(CFLAGS) -o $@ $(SRC)

test: $(BIN)
	sh tests/run_tests.sh

clean:
	rm -f $(BIN)

.PHONY: all test clean
