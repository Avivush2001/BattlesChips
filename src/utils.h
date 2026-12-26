#ifndef UTILS_H
#define UTILS_H

#include "game_board.h"

/* Input and output helpers that are shared by all the types of games. */

/* Size of the buffer for one line of input */
#define LINE_SIZE 64

/* Print a prompt and read one line of input. Exits the game on 'q' or end of input. */
void read_line(const char *prompt, char line[LINE_SIZE]);

void wait_for_enter(const char *prompt);

/* Let the player place their ships on an initialized board. The title is displayed above the board. */
void setup_player_game_board(game_board *board, const char *title);

/* Ask the player for a point on the enemy's board that was not tried yet, and write it to x and y. */
void read_shot(game_board *enemy_board, unsigned *x, unsigned *y);

/* Print who shot, where, and the result of the shot ('hit' or 'no_hit'). */
void print_shot(const char *name, unsigned x, unsigned y, char result);

/* Redraw the screen from the point of view of one player. The enemy ships are revealed when the game is over. */
void display_game(game_board *own_board, game_board *enemy_board, bool game_over);

#endif
