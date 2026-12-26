#include "multiplayer.h"
#include "display.h"
#include "game_board.h"
#include "utils.h"
#include <stdio.h>

/*
  Flow:
  1. Setup: each player in turn waits for Enter, places their ships, checks the result and hides it.
  2. Turns: hide the screen until the current player presses Enter. Show them the last shot of the other player and both
     boards, let them shoot, and show the result until they press Enter. Then switch between current and other.
  3. The game ends when a shot leaves the other player without ships. Both boards are then revealed.

  The screen and its history are cleared whenever the players switch, so they never see each other's ships.
  x, y and result live outside of the loop, because each turn starts by displaying the shot of the previous one.
*/
void play_two_players(void)
{
    static const char *names[2] = {"Player 1", "Player 2"};
    game_board boards[2];
    char prompt[LINE_SIZE];
    unsigned x = 0, y = 0;
    char result = VACANT; /* VACANT means that there was no shot yet */

    for (int i = 0; i < 2; i++) {
        clear_screen_and_history();
        snprintf(prompt, sizeof(prompt), "%s places ships now. Press Enter when ready: ", names[i]);
        wait_for_enter(prompt);
        init_game_board(&boards[i]);
        setup_player_game_board(&boards[i], names[i]);
        clear_screen();
        display_board((board_view){&boards[i], names[i], false});
        wait_for_enter("Your fleet is ready. Press Enter to hide it: ");
    }

    for (int current = 0;; current = 1 - current) {
        int other = 1 - current;

        clear_screen_and_history();
        snprintf(prompt, sizeof(prompt), "%s's turn. Press Enter when ready: ", names[current]);
        wait_for_enter(prompt);

        display_game(&boards[current], &boards[other], false);
        if (result != VACANT) {
            print_shot(names[other], x, y, result);
        }
        read_shot(&boards[other], &x, &y);
        result = try_hit(&boards[other], x, y);

        if (!has_ships_left(&boards[other])) {
            clear_screen();
            display_boards((board_view){&boards[0], names[0], false}, (board_view){&boards[1], names[1], false});
            print_shot(names[current], x, y, result);
            printf("\n%s wins!\n", names[current]);
            return;
        }
        display_game(&boards[current], &boards[other], false);
        print_shot("You", x, y, result);
        wait_for_enter("\nPress Enter to end your turn: ");
    }
}
