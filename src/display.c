#include "display.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define CELL_WIDTH 3
#define LABEL_WIDTH 3
#define GAP "    "

/* Terminal color codes, using the 256 colors palette (48;5;n is the background, 38;5;n is the text) */
#define COLOR_WATER "\033[48;5;24;38;5;74m"
#define COLOR_SHIP "\033[48;5;250;38;5;240m"
#define COLOR_HIT "\033[48;5;160;38;5;231;1m"
#define COLOR_MISS "\033[48;5;24;38;5;231;1m"
#define COLOR_TITLE "\033[1m"
#define COLOR_RESET "\033[0m"

static bool is_terminal(void)
{
    const char *term = getenv("TERM");
    return isatty(STDOUT_FILENO) && term != NULL && strcmp(term, "dumb") != 0;
}

/*
  Flow: check if colors are allowed (the output is a terminal and NO_COLOR is not set). If they are, print the color
  code, the text, and a reset code so the color doesn't leak to the text that follows. Otherwise print only the text.
*/
static void print_colored(const char *color, const char *text)
{
    const char *no_color = getenv("NO_COLOR");

    if (is_terminal() && (no_color == NULL || no_color[0] == '\0')) {
        printf("%s%s%s", color, text, COLOR_RESET);
    } else {
        printf("%s", text);
    }
}

/*
  Every kind of cell has its own symbol, so the board is readable without colors too.

  Flow: match the value of the cell to a color and a symbol, and print them. Every symbol is padded to CELL_WIDTH.
  Anything that is not a ship, a hit or a miss is displayed as water.
*/
static void print_cell(char cell)
{
    switch (cell) {
    case OCCUPIED:
        print_colored(COLOR_SHIP, " ■ ");
        break;
    case HIT:
        print_colored(COLOR_HIT, " X ");
        break;
    case NO_HIT:
        print_colored(COLOR_MISS, " o ");
        break;
    default:
        print_colored(COLOR_WATER, " · ");
        break;
    }
}

/*
  Flow: split the free space around the title between its left and right sides, so it's centered above the cells.
  Then print the left spaces (including the ones above the row labels), the title, and the right spaces. The right
  spaces matter when another board is displayed next to this one.
*/
static void print_title(const char *title)
{
    int width = BOARD_SIZE * CELL_WIDTH;
    int length = (int)strlen(title);
    int left = (length < width) ? (width - length) / 2 : 0;
    int right = (length < width) ? width - length - left : 0;

    printf("%*s", LABEL_WIDTH + left, "");
    print_colored(COLOR_TITLE, title);
    printf("%*s", right, "");
}

static void print_column_labels(void)
{
    printf("%*s", LABEL_WIDTH, "");
    for (int y = 0; y < BOARD_SIZE; y++) {
        printf("%2d ", y + 1);
    }
}

static void print_row(board_view view, int x)
{
    printf(" %c ", 'A' + x);
    for (int y = 0; y < BOARD_SIZE; y++) {
        char cell = view.board->board[x][y];
        print_cell((view.hide_ships && cell == OCCUPIED) ? VACANT : cell);
    }
}

/*
  Flow: print one example of every kind of cell followed by its meaning, all on one line. It uses print_cell, so the
  legend always matches the board.
*/
static void print_legend(void)
{
    printf("\n   ");
    print_cell(VACANT);
    printf(" water   ");
    print_cell(OCCUPIED);
    printf(" ship   ");
    print_cell(HIT);
    printf(" hit   ");
    print_cell(NO_HIT);
    printf(" miss\n\n");
}

/*
  Flow: a terminal is printed line by line, so boards can't be printed one after the other if they are side by side.
  Instead, for every line of the screen, print that line of each one of the boards, with a gap between them.
  The first two lines are the title and the column labels, the rest are the rows of the board.
  The legend is printed once, below all the boards.
*/
static void print_views(const board_view views[], int count)
{
    /* The first two lines are the title and the column labels, the rest are the rows of the board. */
    for (int line = 0; line < BOARD_SIZE + 2; line++) {
        for (int i = 0; i < count; i++) {
            if (i > 0) {
                printf(GAP);
            }
            if (line == 0) {
                print_title(views[i].title);
            } else if (line == 1) {
                print_column_labels();
            } else {
                print_row(views[i], line - 2);
            }
        }
        printf("\n");
    }
    print_legend();
}

void display_board(board_view view)
{
    print_views(&view, 1);
}

void display_boards(board_view left, board_view right)
{
    board_view views[2] = {left, right};
    print_views(views, 2);
}

void clear_screen(void)
{
    if (is_terminal()) {
        printf("\033[H\033[J");
    }
}

void clear_screen_and_history(void)
{
    if (is_terminal()) {
        printf("\033[2J\033[3J\033[H");
    }
}
