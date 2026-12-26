#ifndef NETWORK_H
#define NETWORK_H

/*
  A game of two players on different terminals. This is the game itself, the sockets are handled in net.h.
*/

/* Wait for another player to join, and play a whole game. The host shoots first. */
void host_network_game(void);

/* Join a game that another player is hosting, and play it. */
void join_network_game(void);

#endif
