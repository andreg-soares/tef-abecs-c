.PHONY: test clean
CC ?= cc
CFLAGS = -std=c11 -Wall -Wextra -Werror -g -fsanitize=address,undefined
SRC = src/frame.c src/pinpad.c src/pp_sim.c src/tef.c src/acq_sim.c

test: $(SRC) test/test_all.c
	$(CC) $(CFLAGS) -o test_all test/test_all.c $(SRC)
	./test_all

clean:
	rm -f test_all
