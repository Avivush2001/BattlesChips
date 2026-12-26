#include "ai.h"
#include <stdlib.h>

static bool was_hit(game_board *board, int x, int y)
{
    return x >= 0 && x < BOARD_SIZE && y >= 0 && y < BOARD_SIZE && board->board[x][y] == HIT;
}

static bool was_tried(game_board *board, int x, int y)
{
    return board->board[x][y] == HIT || board->board[x][y] == NO_HIT;
}

/*
  How promising a point is:
  3 - continues a line of two hits, 2 - next to a single hit, 1 - no hits nearby,
  0 - diagonal to a hit, can't be a ship because ships don't touch each other.

  Flow: first rule out points that are diagonal to a hit. Then look at the 4 direct neighbors: if one of them was hit,
  look one point further in the same direction. Two hits in a row are the best score, so return right away. A single
  hit is remembered, while the other directions are checked for something better.
*/
static int score_point(game_board *board, int x, int y)
{
    static const int directions[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int score = 1;

    if (was_hit(board, x + 1, y + 1) || was_hit(board, x + 1, y - 1)
        || was_hit(board, x - 1, y + 1) || was_hit(board, x - 1, y - 1)) {
        return 0;
    }
    for (int i = 0; i < 4; i++) {
        int dx = directions[i][0];
        int dy = directions[i][1];
        if (was_hit(board, x + dx, y + dy)) {
            if (was_hit(board, x + 2 * dx, y + 2 * dy)) {
                return 3;
            }
            score = 2;
        }
    }
    return score;
}

/*
  Flow: go over the whole board and score every point that was not tried yet, keeping the best one so far.
  A better score always replaces the current choice and restarts the count of ties. The n-th point with the same score
  replaces it with a chance of 1/n, which gives all the tied points an equal chance without storing them in a list.
  Finally, shoot at the chosen point.
*/
char ai_take_turn(game_board *board, unsigned *x, unsigned *y)
{
    int best_score = -1;
    int ties = 0;

    /* Choose randomly between all the points that share the best score. */
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (was_tried(board, i, j)) {
                continue;
            }
            int score = score_point(board, i, j);
            if (score > best_score) {
                best_score = score;
                ties = 0;
            }
            if (score == best_score && rand() % ++ties == 0) {
                *x = i;
                *y = j;
            }
        }
    }
    return try_hit(board, *x, *y);
}
