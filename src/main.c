#include "ai.h"
#include "game_board.h"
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
    if (sscanf(line, " %c %c", &command, &extra) == 1 && command == 'q') {
        printf("Bye!\n");
        exit(0);
    }
}

/* Clear the screen and the scrollback, so the other player can't see what was there. */
static void clear_screen(void)
{
    printf("\033[2J\033[3J\033[H");
}

static void wait_for_enter(const char *prompt)
{
    char line[LINE_SIZE];
    read_line(prompt, line);
}

/* Convert a point as displayed (1 to BOARD_SIZE) to board indexes. Returns false if it's out of bounds. */
static bool to_indexes(int in_x, int in_y, unsigned *x, unsigned *y)
{
    if (in_x < 1 || in_x > BOARD_SIZE || in_y < 1 || in_y > BOARD_SIZE) {
        return false;
    }
    *x = in_x - 1;
    *y = in_y - 1;
    return true;
}

static void setup_player_game_board(game_board *board)
{
    char line[LINE_SIZE];

    printf("Place your ships by typing: x y direction\n"
           "Direction is v (vertical, x grows) or h (horizontal, y grows). For example: 3 5 v\n"
           "Type r to place all of your ships randomly, or q to quit at any time.\n");

    for (size_t i = 0; i < FLEET_SIZE;) {
        char prompt[LINE_SIZE];
        char direction, extra;
        int in_x, in_y;
        unsigned x, y;

        printf("\n");
        display_board(board);
        snprintf(prompt, sizeof(prompt), "\nPlace your %s (size %d): ", fleet[i].name, fleet[i].size);
        read_line(prompt, line);

        if (sscanf(line, " %c %c", &direction, &extra) == 1 && direction == 'r') {
            init_game_board(board);
            setup_ai_game_board(board);
            return;
        }
        if (sscanf(line, "%d %d %c %c", &in_x, &in_y, &direction, &extra) != 3
            || (direction != 'v' && direction != 'h')
            || !to_indexes(in_x, in_y, &x, &y)) {
            printf("Invalid input, expected something like: 3 5 v\n");
            continue;
        }
        if (fleet[i].setup(board, x, y, direction == 'v') != VACANT) {
            printf("The %s doesn't fit there. Ships must stay on the board and can't touch each other.\n", fleet[i].name);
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
        char extra;
        int in_x, in_y;

        read_line("\nYour shot (x y): ", line);
        if (sscanf(line, "%d %d %c", &in_x, &in_y, &extra) != 2 || !to_indexes(in_x, in_y, x, y)) {
            printf("Invalid input, expected two numbers from 1 to %d, like: 3 5\n", BOARD_SIZE);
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
    printf("%s shot at x%u y%u: %s\n", name, x + 1, y + 1, result == HIT ? "HIT!" : "miss.");
}

static void display_game(game_board *own_board, game_board *enemy_board)
{
    printf("\nEnemy board:\n");
    display_hidden_board(enemy_board);
    printf("\nYour board:\n");
    display_board(own_board);
}

static void play_against_ai(void)
{
    game_board player_board, ai_board;

    init_game_board(&player_board);
    init_game_board(&ai_board);
    setup_player_game_board(&player_board);
    setup_ai_game_board(&ai_board);

    while (true) {
        unsigned x, y;
        char result;

        display_game(&player_board, &ai_board);
        result = player_take_turn(&ai_board, &x, &y);
        printf("\n");
        print_shot("You", x, y, result);
        if (!has_ships_left(&ai_board)) {
            display_game(&player_board, &ai_board);
            printf("\nYou sank the whole enemy fleet. You win!\n");
            return;
        }

        result = ai_take_turn(&player_board, &x, &y);
        print_shot("Enemy", x, y, result);
        if (!has_ships_left(&player_board)) {
            /* The game is over, so reveal where the enemy ships were. */
            printf("\nEnemy board:\n");
            display_board(&ai_board);
            printf("\nYour board:\n");
            display_board(&player_board);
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
        clear_screen();
        snprintf(prompt, sizeof(prompt), "%s places ships now. Press Enter when ready: ", names[i]);
        wait_for_enter(prompt);
        init_game_board(&boards[i]);
        setup_player_game_board(&boards[i]);
        printf("\n");
        display_board(&boards[i]);
        wait_for_enter("\nYour fleet is ready. Press Enter to hide it: ");
    }

    for (int current = 0;; current = 1 - current) {
        int other = 1 - current;

        clear_screen();
        snprintf(prompt, sizeof(prompt), "%s's turn. Press Enter when ready: ", names[current]);
        wait_for_enter(prompt);

        if (result != VACANT) {
            print_shot(names[other], x, y, result);
        }
        display_game(&boards[current], &boards[other]);
        result = player_take_turn(&boards[other], &x, &y);
        printf("\n");
        print_shot("You", x, y, result);

        if (!has_ships_left(&boards[other])) {
            for (int i = 0; i < 2; i++) {
                printf("\n%s's board:\n", names[i]);
                display_board(&boards[i]);
            }
            printf("\n%s wins!\n", names[current]);
            return;
        }
        wait_for_enter("\nPress Enter to end your turn: ");
    }
}

int main(void)
{
    char line[LINE_SIZE];

    srand((unsigned)time(NULL));

    printf("=== BATTLESHIPS ===\n"
           "%c - water, %c - ship, %c - hit, %c - miss\n\n", VACANT, OCCUPIED, HIT, NO_HIT);

    while (true) {
        int mode;
        char extra;

        read_line("Number of players (1 - against the computer, 2 - on the same terminal): ", line);
        if (sscanf(line, "%d %c", &mode, &extra) == 1 && (mode == 1 || mode == 2)) {
            printf("\n");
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
