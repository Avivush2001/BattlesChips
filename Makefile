CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -g

SRCS = src/main.c src/singleplayer.c src/multiplayer.c src/network.c src/utils.c \
       src/ai.c src/display.c src/game_board.c src/net.c
HDRS = src/singleplayer.h src/multiplayer.h src/network.h src/utils.h \
       src/ai.h src/display.h src/game_board.h src/net.h

battleships: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) -o $@ $(SRCS)

run: battleships
	./battleships

clean:
	rm -rf battleships battleships.dSYM

.PHONY: run clean
