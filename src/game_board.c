#include "game_board.h"
#include <stdio.h>
static char buffer[10][10];

void display_board(game_board *board)
{
    printf("\ty1\ty2\ty3\ty4\ty5\ty6\ty7\ty8\ty9\ty10\n");
    for (int i = 0; i < BOARD_SIZE; i++) {
        printf("x%d\t%c\t%c\t%c\t%c\t%c\t%c\t%c\t%c\t%c\t%c\n",
            i+1,
            board->board[i][0],
            board->board[i][1],
            board->board[i][2],
            board->board[i][3],
            board->board[i][4],
            board->board[i][5],
            board->board[i][6],
            board->board[i][7],
            board->board[i][8],
            board->board[i][9]
        );
    }
}

/* SETUP FUNCTIONS */

/*
  Given a game board struct, set it up randomly for the AI player.

  Currdently a stub that setups a default game_board
*/
void setup_ai_game_board(game_board *board)
{
    setup_battleship(board, 0, 0, true);
    setup_cruiser(board, 0, 2, true);
    setup_cruiser(board, 0, 4, true);
    setup_destroyer(board, 0, 6, true);
    setup_destroyer(board, 3, 6, true);
    setup_destroyer(board, 6, 6, true);
}

/*
  Given a game board, and a point on the board, and a direction (true for vertical, false for horizontal)
  place a battleship. The battleship will be placed starting from the point and along the direction given.
  returns 'vacant' if the setup was successfull, 'occupied' if out of bounds / conflicts with other placements.
*/
char setup_battleship(game_board *board, unsigned x, unsigned y, bool vertical)
{
    bool flag = false;

    if (vertical) {
        flag = ((x + BATTLESHIP_SIZE) > BOARD_SIZE);
        if (!flag) {
            flag = board->board[x][y] == 'X';
            for (int i = 0; i < BATTLESHIP_SIZE; i++) {
                
            }
        }
    } else {
        flag = ((y + BATTLESHIP_SIZE) > BOARD_SIZE);
    }
    
}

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
