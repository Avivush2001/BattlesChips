#include "network.h"
#include "game_board.h"
#include "net.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>

#define MESSAGE_SIZE 128 /* the longest message is "FLEET " and a whole board */
#define DEFAULT_PORT "4242"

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

void host_network_game(void)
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

void join_network_game(void)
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
