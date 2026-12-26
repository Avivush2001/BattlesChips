#include "utils.h"
#include "display.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    const char *name;
    int size;
    char (*setup)(game_board *board, unsigned x, unsigned y, bool vertical);
} ship;

/* Same ships as in setup_ai_game_board. */
static const ship fleet[] = {
    {"battleship", BATTLESHIP_SIZE, setup_battleship},
    {"cruiser", CRUISER_SIZE, setup_cruiser},
    {"cruiser", CRUISER_SIZE, setup_cruiser},
    {"destroyer", DESTROYER_SIZE, setup_destroyer},
    {"destroyer", DESTROYER_SIZE, setup_destroyer},
    {"destroyer", DESTROYER_SIZE, setup_destroyer},
};
#define FLEET_SIZE (sizeof(fleet) / sizeof(fleet[0]))

/*
  Flow: print the prompt and read one line. Then handle the special cases, so the callers don't have to:
  1. The input has ended - exit the game.
  2. The line doesn't fit in the buffer - throw away the rest of it, so it won't be read as the next line, and return an
     empty line.
  3. The line is only the letter q - exit the game.
*/
void read_line(const char *prompt, char line[LINE_SIZE])
{
    char command, extra;

    printf("%s", prompt);
    fflush(stdout);
    if (fgets(line, LINE_SIZE, stdin) == NULL) {
        printf("\nBye!\n");
        exit(0);
    }
    if (strchr(line, '\n') == NULL) {
        /* The line is too long, drop the rest of it and treat it as invalid input. */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {
        }
        line[0] = '\0';
    }
    if (sscanf(line, " %c %c", &command, &extra) == 1 && tolower((unsigned char)command) == 'q') {
        printf("Bye!\n");
        exit(0);
    }
}

void wait_for_enter(const char *prompt)
{
    char line[LINE_SIZE];
    read_line(prompt, line);
}

/*
  Convert a point as displayed (a row letter and a column number, like B5) to board indexes.
  Returns false if it's out of bounds.

  Flow: the distance of the letter from 'A' is the index of the row, and columns are displayed from 1 so subtract 1.
  x and y are written only if both the row and the column are inside the board.
*/
static bool to_indexes(char row, int column, unsigned *x, unsigned *y)
{
    int row_index = toupper((unsigned char)row) - 'A';

    if (row_index < 0 || row_index >= BOARD_SIZE || column < 1 || column > BOARD_SIZE) {
        return false;
    }
    *x = row_index;
    *y = column - 1;
    return true;
}

/*
  Flow: go over the ships of the fleet, and for each one redraw the board and ask where to place it.
  - r: clear the board, place the whole fleet randomly, and finish.
  - Invalid input, or a place where the ship doesn't fit: ask for the same ship again.
  - Otherwise the ship was placed, so continue to the next one. This is the only case where i grows.

  The screen is cleared on every step, so errors are saved in message and displayed after the next redraw.
*/
void setup_player_game_board(game_board *board, const char *title)
{
    char line[LINE_SIZE];
    char message[LINE_SIZE * 2] = "";

    for (size_t i = 0; i < FLEET_SIZE;) {
        char prompt[LINE_SIZE];
        char row, direction, extra;
        int column;
        unsigned x, y;

        clear_screen();
        display_board((board_view){board, title, false});
        printf("Type a point and a direction, h (to the right) or v (down). For example: B5 v\n"
               "Type r to place all of your ships randomly, or q to quit at any time.\n"
               "\n%s\n", message);
        message[0] = '\0';
        snprintf(prompt, sizeof(prompt), "Place your %s (size %d): ", fleet[i].name, fleet[i].size);
        read_line(prompt, line);

        if (sscanf(line, " %c %c", &direction, &extra) == 1 && tolower((unsigned char)direction) == 'r') {
            init_game_board(board);
            setup_ai_game_board(board);
            return;
        }
        if (sscanf(line, " %c%2d %c %c", &row, &column, &direction, &extra) != 3
            || !strchr("vVhH", direction)
            || !to_indexes(row, column, &x, &y)) {
            snprintf(message, sizeof(message), "Invalid input, expected something like: B5 v");
            continue;
        }
        if (fleet[i].setup(board, x, y, tolower((unsigned char)direction) == 'v') != VACANT) {
            snprintf(message, sizeof(message),
                     "The %s doesn't fit there. Ships must stay on the board and can't touch each other.",
                     fleet[i].name);
            continue;
        }
        i++;
    }
}

/*
  Flow: keep asking for a point until it's written correctly, inside the board, and was not tried before. This only chooses
  the point, the caller does the shooting. That's because in a network game the other side decides if it was a hit.
*/
void read_shot(game_board *enemy_board, unsigned *x, unsigned *y)
{
    char line[LINE_SIZE];

    while (true) {
        char row, extra;
        int column;

        read_line("\nYour shot: ", line);
        if (sscanf(line, " %c%2d %c", &row, &column, &extra) != 2 || !to_indexes(row, column, x, y)) {
            printf("Invalid input, expected a letter from A to %c and a number from 1 to %d, like: B5\n",
                   'A' + BOARD_SIZE - 1, BOARD_SIZE);
            continue;
        }

        char cell = enemy_board->board[*x][*y];
        if (cell != HIT && cell != NO_HIT) {
            return;
        }
        printf("You already tried that point.\n");
    }
}

void print_shot(const char *name, unsigned x, unsigned y, char result)
{
    printf("%s shot at %c%u: %s\n", name, 'A' + (int)x, y + 1, result == HIT ? "HIT!" : "miss.");
}

void display_game(game_board *own_board, game_board *enemy_board, bool game_over)
{
    clear_screen();
    display_boards((board_view){enemy_board, "ENEMY WATERS", !game_over},
                   (board_view){own_board, "YOUR FLEET", false});
}
