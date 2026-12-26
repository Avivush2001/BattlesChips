#include "singleplayer.h"
#include "ai.h"
#include "game_board.h"
#include "utils.h"
#include <stdio.h>

/*
  Flow:
  1. Setup: the player places their ships, and the computer's ships are placed randomly.
  2. Every round, the player shoots and then the computer shoots back. The screen is redrawn once at the end of the round,
     with the results of both shots below the boards.
  3. After each shot, check if the side that was shot at has ships left. If not, reveal the computer's board, announce the
     result and return. If the player wins, the computer doesn't get to shoot back.
*/
void play_against_ai(void)
{
    game_board player_board, ai_board;

    init_game_board(&player_board);
    init_game_board(&ai_board);
    setup_player_game_board(&player_board, "YOUR FLEET");
    setup_ai_game_board(&ai_board);
    display_game(&player_board, &ai_board, false);

    while (true) {
        unsigned x, y, ai_x, ai_y;
        char result, ai_result;

        read_shot(&ai_board, &x, &y);
        result = try_hit(&ai_board, x, y);
        if (!has_ships_left(&ai_board)) {
            display_game(&player_board, &ai_board, true);
            print_shot("You", x, y, result);
            printf("\nYou sank the whole enemy fleet. You win!\n");
            return;
        }

        ai_result = ai_take_turn(&player_board, &ai_x, &ai_y);
        bool game_over = !has_ships_left(&player_board);

        display_game(&player_board, &ai_board, game_over);
        print_shot("You", x, y, result);
        print_shot("Enemy", ai_x, ai_y, ai_result);
        if (game_over) {
            printf("\nYour whole fleet was sunk. You lose!\n");
            return;
        }
    }
}
