.PHONY: test demo clean
CC ?= cc
CFLAGS = -std=c11 -Wall -Wextra -Werror -g -fsanitize=address,undefined
SRC = src/frame.c src/pinpad.c src/pp_sim.c src/tef.c src/acq_sim.c

test: $(SRC) test/test_all.c
	$(CC) $(CFLAGS) -o test_all test/test_all.c $(SRC)
	./test_all

demo: $(SRC) examples/demo.c
	$(CC) $(CFLAGS) -o demo examples/demo.c $(SRC)
	./demo

clean:
	rm -f test_all demo
