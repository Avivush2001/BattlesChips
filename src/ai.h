#ifndef AI_H
#define AI_H

#include "game_board.h"

/*
  Play one AI turn against the given (player's) board. The point that was chosen is written to x and y.
  The AI only looks at previous hits and misses, never at the ships that were not hit yet.
  The board must have at least one point that was not tried yet.
  returns 'hit' or 'no_hit', same as try_hit.
*/
char ai_take_turn(game_board *board, unsigned *x, unsigned *y);

#endif
