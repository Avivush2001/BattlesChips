#include "game_board.h"
#include <stdlib.h>

/*
  Returns true if there is a ship on the point or on any of the 8 points around it.

  Flow: go over the 3x3 square around the point, and stop at the first point that is not vacant. The loops start and
  end inside the board, so points on the edges have a smaller square.
*/
static bool is_near_ship(game_board *board, unsigned x, unsigned y)
{
    for (unsigned i = (x > 0) ? x - 1 : 0; i <= x + 1 && i < BOARD_SIZE; i++) {
        for (unsigned j = (y > 0) ? y - 1 : 0; j <= y + 1 && j < BOARD_SIZE; j++) {
            if (board->board[i][j] != VACANT) {
                return true;
            }
        }
    }
    return false;
}

/*
  Shared logic of all the setup_<ship> functions. Nothing is written to the board unless the whole ship fits.

  Flow: turn the direction into a step (dx, dy), so both directions share the same code. Then:
  1. Check that the ship starts and ends inside the board.
  2. Walk along the ship and check that no point is on another ship or touches one.
  3. Only if everything is fine, walk again and place the ship.
*/
static char setup_ship(game_board *board, unsigned x, unsigned y, bool vertical, unsigned size)
{
    unsigned dx = vertical ? 1 : 0;
    unsigned dy = vertical ? 0 : 1;

    if (x >= BOARD_SIZE || y >= BOARD_SIZE || (vertical ? x : y) + size > BOARD_SIZE) {
        return OCCUPIED;
    }
    for (unsigned i = 0; i < size; i++) {
        if (is_near_ship(board, x + i * dx, y + i * dy)) {
            return OCCUPIED;
        }
    }
    for (unsigned i = 0; i < size; i++) {
        board->board[x + i * dx][y + i * dy] = OCCUPIED;
    }
    return VACANT;
}

/* Keep trying random positions until the ship fits. */
static void setup_ship_randomly(game_board *board, unsigned size)
{
    while (setup_ship(board, rand() % BOARD_SIZE, rand() % BOARD_SIZE, rand() % 2, size) != VACANT) {
    }
}

/* SETUP FUNCTIONS */

/*
  Given an initialized game board struct, set it up randomly for the AI player.
  Uses rand(), so call srand() beforehand.
*/
void setup_ai_game_board(game_board *board)
{
    setup_ship_randomly(board, BATTLESHIP_SIZE);
    setup_ship_randomly(board, CRUISER_SIZE);
    setup_ship_randomly(board, CRUISER_SIZE);
    setup_ship_randomly(board, DESTROYER_SIZE);
    setup_ship_randomly(board, DESTROYER_SIZE);
    setup_ship_randomly(board, DESTROYER_SIZE);
}

/*
  Given a game board, and a point on the board, and a direction (true for vertical, false for horizontal)
  place a battleship. The battleship will be placed starting from the point and along the direction given.
  returns 'vacant' if the setup was successfull, 'occupied' if out of bounds / conflicts with other placements.
*/
char setup_battleship(game_board *board, unsigned x, unsigned y, bool vertical)
{
    return setup_ship(board, x, y, vertical, BATTLESHIP_SIZE);
}

/*
  Given a game board, and a point on the board, and a direction (true for vertical, false for horizontal)
  place a cruiser. The cruiser will be placed starting from the point and along the direction given.
  returns 'vacant' if the setup was successfull, 'occupied' if out of bounds / conflicts with other placements.
*/
char setup_cruiser(game_board *board, unsigned x, unsigned y, bool vertical)
{
    return setup_ship(board, x, y, vertical, CRUISER_SIZE);
}

/*
  Given a game board, and a point on the board, and a direction (true for vertical, false for horizontal)
  place a destroyer. The destroyer will be placed starting from the point and along the direction given.
  returns 'vacant' if the setup was successfull, 'occupied' if out of bounds / conflicts with other placements.
*/
char setup_destroyer(game_board *board, unsigned x, unsigned y, bool vertical)
{
    return setup_ship(board, x, y, vertical, DESTROYER_SIZE);
}

/*
  Given a point on the board, try to hit it. Returns 'hit' if it was hit, 'no_hit' if nothing was hit, and 'occupied' if
  the point is out of bounds / already tried to hit.

  Flow: reject points that are out of bounds or already tried, without changing the board. Otherwise, a ship becomes a
  hit and water becomes a miss. The new value of the point is also the result.
*/
char try_hit(game_board *board, unsigned x, unsigned y)
{
    if (x >= BOARD_SIZE || y >= BOARD_SIZE) {
        return OCCUPIED;
    }

    char *cell = &board->board[x][y];
    if (*cell == HIT || *cell == NO_HIT) {
        return OCCUPIED;
    }
    *cell = (*cell == OCCUPIED) ? HIT : NO_HIT;
    return *cell;
}

bool has_ships_left(game_board *board)
{
    return memchr(board->board, OCCUPIED, sizeof(board->board)) != NULL;
}
