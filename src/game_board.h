#ifndef GAMEBOARD_H
#define GAMEBOARD_H

#include <stdbool.h>

#define BOARD_SIZE 10
#define BATTLESHIP_SIZE 4
#define CRUISER_SIZE 3
#define DESTROYER_SIZE 2

#define VACANT '*'
#define OCCUPIED '$'
#define HIT 'X'
#define NO_HIT 'O'


typedef struct {
    char board[10][10];
} game_board;


#define init_game_board(board) memset(board, vacant, sizeof(game_board))

void display_board(game_board *board);

/* SETUP FUNCTIONS */


/* IMPORTANT NOTE, input expected to be sanitized beforehand, i.e. gameboards initialized, x and y in legal position, etc. */
/*
  Given a game board struct, set it up randomly for the AI player.

  Currdently a stub that setups a default game_board
*/
void setup_ai_game_board(game_board *board);

/*
  Given a game board, and a point on the board, and a direction (true for vertical, false for horizontal)
  place a battleship. The battleship will be placed starting from the point and along the direction given.
  returns 'vacant' if the setup was successfull, 'occupied' if out of bounds / conflicts with other placements.
*/
char setup_battleship(game_board *board, unsigned x, unsigned y, bool vertical);

/*
  Given a game board, and a point on the board, and a direction (true for vertical, false for horizontal)
  place a cruiser. The cruiser will be placed starting from the point and along the direction given.
  returns 'vacant' if the setup was successfull, 'occupied' if out of bounds / conflicts with other placements.
*/
char setup_cruiser(game_board *board, unsigned x, unsigned y, bool vertical);

/*
  Given a game board, and a point on the board, and a direction (true for vertical, false for horizontal)
  place a destroyer. The destroyer will be placed starting from the point and along the direction given.
  returns 'vacant' if the setup was successfull, 'occupied' if out of bounds / conflicts with other placements.
*/
char setup_destroyer(game_board *board, unsigned x, unsigned y, bool vertical);

/* Given a point on the board, try to hit it. Returns 'hit' if it was hit, 'no_hit' if nothing was hit, and 'occupied' if the point is
out of bounds / already tried to hit. */
char try_hit(game_board *board, unsigned x, unsigned y);

#endif