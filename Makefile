CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -g

SRCS = src/main.c src/ai.c src/display.c src/game_board.c
HDRS = src/ai.h src/display.h src/game_board.h

battleships: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) -o $@ $(SRCS)

run: battleships
	./battleships

clean:
	rm -rf battleships battleships.dSYM

.PHONY: run clean
