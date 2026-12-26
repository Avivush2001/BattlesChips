#include "display.h"
#include "multiplayer.h"
#include "network.h"
#include "singleplayer.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/*
  Flow: seed the random numbers, display the menu, and ask for a game until the input is valid. The chosen number is used
  as an index to the modes array, which holds the function that plays each type of game. That function returns when the
  game is over, and then the program ends.
*/
int main(void)
{
    static void (*const modes[])(void) = {play_against_ai, play_two_players, host_network_game, join_network_game};
    char line[LINE_SIZE];

    /* The process id is there so two games that start at the same second won't get the same random fleet. */
    srand((unsigned)time(NULL) ^ ((unsigned)getpid() << 16));

    clear_screen();
    printf("=== BATTLESHIPS ===\n\n"
           "1 - play against the computer\n"
           "2 - two players on this terminal\n"
           "3 - host a network game\n"
           "4 - join a network game\n\n");

    while (true) {
        int mode;
        char extra;

        read_line("Choose a game (1-4): ", line);
        if (sscanf(line, "%d %c", &mode, &extra) == 1 && mode >= 1 && mode <= 4) {
            modes[mode - 1]();
            return 0;
        }
        printf("Invalid input, expected a number from 1 to 4.\n");
    }
}
