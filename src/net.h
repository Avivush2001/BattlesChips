#ifndef NET_H
#define NET_H

#include <stdbool.h>
#include <stddef.h>

/*
  A small layer over TCP sockets. The two games send each other short lines of text, one message per line.
  All the functions that return a socket return -1 on failure.
*/

/* Start listening on the given port. Returns the listening socket. */
int net_listen(const char *port);

/* Accept a connection and make sure that the other side is this game. Returns the connected socket. */
int net_accept(int listener);

/* Connect to a hosted game and make sure that the other side is this game. Returns the connected socket. */
int net_connect(const char *address, const char *port);

void net_close(int fd);

/* Wait for the socket or for keyboard input. Returns true if the socket is ready, false if there is keyboard input. */
bool net_wait(int fd);

/* Send one line, given without the '\n'. Returns false if the connection was lost. */
bool net_send_line(int fd, const char *line);

/* Read one line, without the '\n'. Returns false if the connection was lost or the line doesn't fit. */
bool net_read_line(int fd, char *line, size_t size);

#endif
