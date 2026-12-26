#define _POSIX_C_SOURCE 200809L

#include "net.h"
#include <errno.h>
#include <netdb.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

/* Both sides send this line first. Change the number whenever the messages change. */
#define GREETING "BATTLESHIPS 1"

/* How long to wait for the rest of a message, once the other side started sending it. */
#define READ_TIMEOUT_SECONDS 5

/*
  Flow: describe the kind of address that is needed, and let getaddrinfo translate the name and the port to a list of
  addresses. Without an address (NULL) the result is for listening, on all the IPv4 addresses of this computer.
  With an address it's for connecting, and can be IPv4 or IPv6.
  Returns NULL on failure. Otherwise, the caller should free the list with freeaddrinfo.
*/
static struct addrinfo *find_addresses(const char *address, const char *port)
{
    struct addrinfo hints;
    struct addrinfo *addresses;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = (address == NULL) ? AF_INET : AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = (address == NULL) ? AI_PASSIVE : 0;
    if (getaddrinfo(address, port, &hints, &addresses) != 0) {
        return NULL;
    }
    return addresses;
}

/*
  Prepare a new connection and exchange greetings. Closes the socket and returns -1 on failure.

  Flow: set a timeout for reading, so a silent connection can't block the game forever. Then send our greeting, read the
  greeting of the other side and compare them. Both sides send first and read second, so neither waits for the other.
  If any step fails, the other side is not this game (or not the same version of it).
*/
static int greet(int fd)
{
    struct timeval timeout = {READ_TIMEOUT_SECONDS, 0};
    char line[sizeof(GREETING)];

    /* Get an error instead of being killed when writing to a closed connection. */
    signal(SIGPIPE, SIG_IGN);

    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0
        || !net_send_line(fd, GREETING)
        || !net_read_line(fd, line, sizeof(line))
        || strcmp(line, GREETING) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

/*
  Flow: find the address to listen on, create a socket, bind it to the port, and start listening. If binding or listening
  fails (usually because the port is in use), close the socket and return -1. The addresses are freed either way.
*/
int net_listen(const char *port)
{
    struct addrinfo *addresses = find_addresses(NULL, port);
    int reuse = 1;
    int fd;

    if (addresses == NULL) {
        return -1;
    }
    fd = socket(addresses->ai_family, addresses->ai_socktype, addresses->ai_protocol);
    if (fd >= 0) {
        /* Allows hosting again on the same port right after a game. */
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
        if (bind(fd, addresses->ai_addr, addresses->ai_addrlen) != 0 || listen(fd, 1) != 0) {
            close(fd);
            fd = -1;
        }
    }
    freeaddrinfo(addresses);
    return fd;
}

int net_accept(int listener)
{
    int fd = accept(listener, NULL, NULL);
    return (fd < 0) ? -1 : greet(fd);
}

/*
  Flow: find all the addresses of the host, and try to connect to them one by one until one works. A socket that failed to
  connect can't be used again, so close it and create a new one for the next address. Once connected, exchange greetings
  to make sure that the other side is this game.
*/
int net_connect(const char *address, const char *port)
{
    struct addrinfo *addresses = find_addresses(address, port);
    int fd = -1;

    /* A name can have several addresses, use the first one that works. */
    for (struct addrinfo *a = addresses; a != NULL && fd < 0; a = a->ai_next) {
        fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (fd >= 0 && connect(fd, a->ai_addr, a->ai_addrlen) != 0) {
            close(fd);
            fd = -1;
        }
    }
    if (addresses != NULL) {
        freeaddrinfo(addresses);
    }
    return (fd < 0) ? -1 : greet(fd);
}

void net_close(int fd)
{
    close(fd);
}

/*
  Flow: select sleeps until there is something to read from the keyboard or from the socket. If both are ready, the socket
  goes first. If select was interrupted by a signal, try again. On any other error return true, so the caller will try to
  use the socket and find the problem there.
*/
bool net_wait(int fd)
{
    while (true) {
        fd_set fds;

        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);
        FD_SET(fd, &fds);
        if (select(fd + 1, &fds, NULL, NULL, NULL) > 0) {
            return FD_ISSET(fd, &fds);
        }
        if (errno != EINTR) {
            return true; /* the next read will report the problem */
        }
    }
}

/*
  Flow: send may send only a part of the data, so keep calling it with whatever is left until everything was sent.
  If it was interrupted by a signal, try again. Returns false on any other error.
*/
static bool send_all(int fd, const char *data, size_t length)
{
    while (length > 0) {
        ssize_t sent = send(fd, data, length, 0);
        if (sent < 0 && errno == EINTR) {
            continue;
        }
        if (sent <= 0) {
            return false;
        }
        data += sent;
        length -= (size_t)sent;
    }
    return true;
}

bool net_send_line(int fd, const char *line)
{
    return send_all(fd, line, strlen(line)) && send_all(fd, "\n", 1);
}

/*
  Flow: read one character at a time and add it to the line, until a '\n' arrives. The '\n' is replaced with the end of the
  string. Fail if the connection was closed, if nothing arrived before the timeout, or if the buffer is full before the
  line ended.
*/
bool net_read_line(int fd, char *line, size_t size)
{
    size_t length = 0;

    /* Messages are tiny, so read one character at a time and never read past the end of the line. */
    while (length < size) {
        char c;
        ssize_t received = recv(fd, &c, 1, 0);

        if (received < 0 && errno == EINTR) {
            continue;
        }
        if (received <= 0) {
            return false;
        }
        if (c == '\n') {
            line[length] = '\0';
            return true;
        }
        line[length++] = c;
    }
    return false;
}
