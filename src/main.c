#include "ai.h"
#include "display.h"
#include "game_board.h"
#include "net.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define LINE_SIZE 64
#define MESSAGE_SIZE 128 /* the longest message is "FLEET " and a whole board */
#define DEFAULT_PORT "4242"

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
  Ask the player for a point on the enemy's board that was not tried yet, and write it to x and y.
*/
static void read_shot(game_board *enemy_board, unsigned *x, unsigned *y)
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

        read_shot(&ai_board, &x, &y);
        result = try_hit(&ai_board, x, y);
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
        read_shot(&boards[other], &x, &y);
        result = try_hit(&boards[other], x, y);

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

/*
  NETWORK GAME

  Every player keeps their own board and only knows about the other board what the other side tells them.
  After the greeting (see net.c), the messages are:
  READY        - finished placing the ships.
  SHOT x y     - shoot at a point, given as board indexes.
  HIT / MISS   - the answer to a shot.
  LOST         - the answer to a shot that hit the last part of the fleet.
  FLEET cells  - the answer to LOST, the winner's board, so the loser can see where the ships were.
*/

static void exit_connection_lost(void)
{
    printf("\nThe connection was lost, the other player probably left. The game is over.\n");
    exit(0);
}

static void exit_bad_message(void)
{
    printf("\nGot an unexpected message from the other player's game. The game is over.\n");
    exit(1);
}

/* Wait until the socket is ready. Lines that are typed in the meantime are ignored, except for 'q' that still quits. */
static void wait_for_socket(int fd)
{
    char line[LINE_SIZE];

    fflush(stdout);
    while (!net_wait(fd)) {
        read_line("", line);
        printf("Still waiting for the other player... (q to quit)\n");
        fflush(stdout);
    }
}

static void send_message(int fd, const char *message)
{
    if (!net_send_line(fd, message)) {
        exit_connection_lost();
    }
}

static void receive_message(int fd, char message[MESSAGE_SIZE])
{
    wait_for_socket(fd);
    if (!net_read_line(fd, message, MESSAGE_SIZE)) {
        exit_connection_lost();
    }
}

static void send_fleet(int fd, game_board *board)
{
    char message[MESSAGE_SIZE];

    snprintf(message, sizeof(message), "FLEET %.*s", (int)sizeof(board->board), &board->board[0][0]);
    send_message(fd, message);
}

/* Mark the enemy ships that were not hit on our copy of the enemy's board. */
static void receive_fleet(int fd, game_board *enemy_board)
{
    char message[MESSAGE_SIZE];
    const char *cells = message + strlen("FLEET ");

    receive_message(fd, message);
    if (strncmp(message, "FLEET ", strlen("FLEET ")) != 0 || strlen(cells) != sizeof(enemy_board->board)) {
        exit_bad_message();
    }
    for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++) {
        char *cell = &enemy_board->board[i / BOARD_SIZE][i % BOARD_SIZE];
        if (*cell == VACANT && cells[i] == OCCUPIED) {
            *cell = OCCUPIED;
        }
    }
}

/* Shoot at the other player. Returns true if it was the winning shot. */
static bool shoot_over_network(int fd, game_board *enemy_board, unsigned *x, unsigned *y, char *result)
{
    char message[MESSAGE_SIZE];

    read_shot(enemy_board, x, y);
    snprintf(message, sizeof(message), "SHOT %u %u", *x, *y);
    send_message(fd, message);

    receive_message(fd, message);
    bool won = strcmp(message, "LOST") == 0;
    if (won || strcmp(message, "HIT") == 0) {
        *result = HIT;
    } else if (strcmp(message, "MISS") == 0) {
        *result = NO_HIT;
    } else {
        exit_bad_message();
    }
    enemy_board->board[*x][*y] = *result;
    return won;
}

/* Wait for the other player's shot and answer it. Returns true if it was the losing shot. */
static bool get_shot_over_network(int fd, game_board *own_board, unsigned *x, unsigned *y, char *result)
{
    char message[MESSAGE_SIZE];

    receive_message(fd, message);
    if (sscanf(message, "SHOT %u %u", x, y) != 2) {
        exit_bad_message();
    }
    *result = try_hit(own_board, *x, *y);
    if (*result == OCCUPIED) {
        exit_bad_message();
    }

    bool lost = !has_ships_left(own_board);
    send_message(fd, lost ? "LOST" : (*result == HIT ? "HIT" : "MISS"));
    return lost;
}

static void play_over_network(int fd, bool my_turn)
{
    game_board own_board, enemy_board;
    char message[MESSAGE_SIZE];

    init_game_board(&own_board);
    init_game_board(&enemy_board);
    setup_player_game_board(&own_board, "YOUR FLEET");
    send_message(fd, "READY");

    display_game(&own_board, &enemy_board, false);
    printf("Waiting for the other player to place their ships... (q to quit)\n");
    receive_message(fd, message);
    if (strcmp(message, "READY") != 0) {
        exit_bad_message();
    }

    display_game(&own_board, &enemy_board, false);
    printf("Both fleets are ready. %s\n", my_turn ? "You shoot first." : "The other player shoots first.");

    while (true) {
        unsigned x, y;
        char result;
        bool game_over;

        if (my_turn) {
            game_over = shoot_over_network(fd, &enemy_board, &x, &y, &result);
            if (game_over) {
                send_fleet(fd, &own_board);
            }
        } else {
            printf("\nWaiting for the other player's shot... (q to quit)\n");
            game_over = get_shot_over_network(fd, &own_board, &x, &y, &result);
            if (game_over) {
                receive_fleet(fd, &enemy_board);
            }
        }

        display_game(&own_board, &enemy_board, game_over);
        print_shot(my_turn ? "You" : "Enemy", x, y, result);
        if (game_over) {
            printf("\n%s\n", my_turn ? "You sank the whole enemy fleet. You win!"
                                     : "Your whole fleet was sunk. You lose!");
            net_close(fd);
            return;
        }
        my_turn = !my_turn;
    }
}

/* Read one word. If the line is empty, use the default value. */
static void read_word(const char *prompt, const char *default_value, char word[LINE_SIZE])
{
    char line[LINE_SIZE];

    read_line(prompt, line);
    if (sscanf(line, "%63s", word) != 1) {
        snprintf(word, LINE_SIZE, "%s", default_value);
    }
}

static void read_port(char port[LINE_SIZE])
{
    while (true) {
        int number;
        char extra;

        read_word("Port (Enter for " DEFAULT_PORT "): ", DEFAULT_PORT, port);
        if (sscanf(port, "%6d%c", &number, &extra) == 1 && number >= 1 && number <= 65535) {
            return;
        }
        printf("Invalid input, expected a number from 1 to 65535.\n");
    }
}

static void host_network_game(void)
{
    char port[LINE_SIZE];
    int listener, fd;

    while (true) {
        read_port(port);
        listener = net_listen(port);
        if (listener >= 0) {
            break;
        }
        printf("Can't use port %s, it may already be in use. Try another one.\n", port);
    }

    printf("\nWaiting for another player to join on port %s... (q to quit)\n", port);
    do {
        wait_for_socket(listener);
        fd = net_accept(listener); /* fails if something that is not this game connected, so keep waiting */
    } while (fd < 0);
    net_close(listener);

    play_over_network(fd, true);
}

static void join_network_game(void)
{
    char address[LINE_SIZE], port[LINE_SIZE];
    int fd;

    while (true) {
        read_word("Address of the host (Enter for this computer): ", "localhost", address);
        read_port(port);
        printf("Connecting...\n");
        fflush(stdout);
        fd = net_connect(address, port);
        if (fd >= 0) {
            break;
        }
        printf("Couldn't join a game at %s, port %s. Is the other player hosting?\n\n", address, port);
    }

    play_over_network(fd, false);
}

int main(void)
{
    static void (*const modes[])(void) = {play_against_ai, play_two_players, host_network_game, join_network_game};
    char line[LINE_SIZE];

    /* The process id is there so two games that start at the same second won't get the same random fleet. */
    srand((unsigned)time(NULL) ^ ((unsigned)getpid() << 16));

    clear_screen();
    printf("=== BATTLESHIPS ===\n\n"
           "1 - play against the computer\n"
           "2 - two players on this terminal\n"
           "3 - host a network game\n"
           "4 - join a network game\n\n");

    while (true) {
        int mode;
        char extra;

        read_line("Choose a game (1-4): ", line);
        if (sscanf(line, "%d %c", &mode, &extra) == 1 && mode >= 1 && mode <= 4) {
            modes[mode - 1]();
            return 0;
        }
        printf("Invalid input, expected a number from 1 to 4.\n");
    }
}
