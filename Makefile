CC      = gcc
CFLAGS  = -std=c18 -Wall -Wextra -Wpedantic -Iinclude -g

SRC     = src/packet_codec.c
TEST    = test/test_packet_codec.c

.PHONY: test clean

test: $(SRC) $(TEST)
	$(CC) $(CFLAGS) $(SRC) $(TEST) -o test_runner
	./test_runner

clean:
	rm -f test_runner
