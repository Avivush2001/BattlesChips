#include "ai.h"
#include "display.h"
#include "game_board.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define LINE_SIZE 64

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

/* Print a prompt and read one line of input. Exits the game on 'q' or end of input. */
static void read_line(const char *prompt, char line[LINE_SIZE])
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

static void wait_for_enter(const char *prompt)
{
    char line[LINE_SIZE];
    read_line(prompt, line);
}

/*
  Convert a point as displayed (a row letter and a column number, like B5) to board indexes.
  Returns false if it's out of bounds.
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

static void setup_player_game_board(game_board *board, const char *title)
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
  Ask the player for a point and shoot at it. The point that was chosen is written to x and y.
  returns 'hit' or 'no_hit', same as try_hit.
*/
static char player_take_turn(game_board *enemy_board, unsigned *x, unsigned *y)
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

        char result = try_hit(enemy_board, *x, *y);
        if (result != OCCUPIED) {
            return result;
        }
        printf("You already tried that point.\n");
    }
}

static void print_shot(const char *name, unsigned x, unsigned y, char result)
{
    printf("%s shot at %c%u: %s\n", name, 'A' + (int)x, y + 1, result == HIT ? "HIT!" : "miss.");
}

/* Redraw the screen from the point of view of one player. The enemy ships are revealed when the game is over. */
static void display_game(game_board *own_board, game_board *enemy_board, bool game_over)
{
    clear_screen();
    display_boards((board_view){enemy_board, "ENEMY WATERS", !game_over},
                   (board_view){own_board, "YOUR FLEET", false});
}

static void play_against_ai(void)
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

        result = player_take_turn(&ai_board, &x, &y);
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

/* Two players on the same terminal. The screen is cleared whenever the players switch. */
static void play_two_players(void)
{
    static const char *names[2] = {"Player 1", "Player 2"};
    game_board boards[2];
    char prompt[LINE_SIZE];
    unsigned x = 0, y = 0;
    char result = VACANT; /* VACANT means that there was no shot yet */

    for (int i = 0; i < 2; i++) {
        clear_screen_and_history();
        snprintf(prompt, sizeof(prompt), "%s places ships now. Press Enter when ready: ", names[i]);
        wait_for_enter(prompt);
        init_game_board(&boards[i]);
        setup_player_game_board(&boards[i], names[i]);
        clear_screen();
        display_board((board_view){&boards[i], names[i], false});
        wait_for_enter("Your fleet is ready. Press Enter to hide it: ");
    }

    for (int current = 0;; current = 1 - current) {
        int other = 1 - current;

        clear_screen_and_history();
        snprintf(prompt, sizeof(prompt), "%s's turn. Press Enter when ready: ", names[current]);
        wait_for_enter(prompt);

        display_game(&boards[current], &boards[other], false);
        if (result != VACANT) {
            print_shot(names[other], x, y, result);
        }
        result = player_take_turn(&boards[other], &x, &y);

        if (!has_ships_left(&boards[other])) {
            clear_screen();
            display_boards((board_view){&boards[0], names[0], false}, (board_view){&boards[1], names[1], false});
            print_shot(names[current], x, y, result);
            printf("\n%s wins!\n", names[current]);
            return;
        }
        display_game(&boards[current], &boards[other], false);
        print_shot("You", x, y, result);
        wait_for_enter("\nPress Enter to end your turn: ");
    }
}

int main(void)
{
    char line[LINE_SIZE];

    srand((unsigned)time(NULL));

    clear_screen();
    printf("=== BATTLESHIPS ===\n\n");

    while (true) {
        int mode;
        char extra;

        read_line("Number of players (1 - against the computer, 2 - on the same terminal): ", line);
        if (sscanf(line, "%d %c", &mode, &extra) == 1 && (mode == 1 || mode == 2)) {
            if (mode == 1) {
                play_against_ai();
            } else {
                play_two_players();
            }
            return 0;
        }
        printf("Invalid input, expected 1 or 2.\n");
    }
}
