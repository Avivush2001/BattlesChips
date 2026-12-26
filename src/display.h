#ifndef DISPLAY_H
#define DISPLAY_H

#include "game_board.h"

/*
  Everything that is drawn on the terminal. Colors and screen clearing are skipped when the output is not a terminal,
  and colors can also be turned off by setting the NO_COLOR environment variable.
*/

/* A board together with the way it should be displayed. */
typedef struct {
    game_board *board;
    const char *title;
    bool hide_ships; /* show ships that were not hit yet as water, used for the opponent's board */
} board_view;

void display_board(board_view view);

/* Display two boards side by side. */
void display_boards(board_view left, board_view right);

/* Clear the visible screen before drawing the next one. */
void clear_screen(void);

/* Clear the screen and the scrollback, so the other player can't see what was there. */
void clear_screen_and_history(void);

#endif
