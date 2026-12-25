#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <signal.h>

#ifndef MAX_QUEUE
#define MAX_QUEUE 16
#endif

static void die(const char *msg) {
  perror(msg);
  exit(1);
}

struct addrinfo *setup_address(char *port) {
  struct addrinfo *server;
  struct addrinfo hints;
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;        /* Includes AF_INET and AF_INET6 */
  hints.ai_socktype = SOCK_STREAM;    /* Essentially TCP/IP */
  hints.ai_flags = AI_PASSIVE;        /* Set up for server socket */

  int rv = getaddrinfo(NULL, port, &hints, &server); /* No address! */
  if (rv != 0) {
    printf("getaddrinfo failed: %s\n", gai_strerror(rv));
    return NULL;
  }
  return server;
}

// Simple echo protocol: read bytes and write them back until client closes.
static void serve_client(int conn_socket) {
  char buf[4096];

  while (1) {
    ssize_t r = read(conn_socket, buf, sizeof(buf));
    if (r < 0) {
      if (errno == EINTR) continue;
      perror("read");
      return;
    }
    if (r == 0) {
      // Client closed connection
      fprintf(stderr, "Client disconnected\n");
      return;
    }

    /* Print exactly what was received */
    fprintf(stderr, "Server received %zd bytes: ", r);
    fwrite(buf, 1, r, stderr);
    fprintf(stderr, "\n");

    /* Echo back to client (handle partial writes) */
    ssize_t off = 0;
    while (off < r) {
      ssize_t w = write(conn_socket, buf + off, (size_t)(r - off));
      if (w < 0) {
        if (errno == EINTR) continue;
        perror("write");
        return;
      }
      off += w;
    }
  }
}

int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s <port>\n", argv[0]);
    fprintf(stderr, "Example: %s 9090\n", argv[0]);
    return 2;
  }

  // Avoid server dying if it writes to a closed socket
  signal(SIGPIPE, SIG_IGN);

  char *port_name = argv[1];

  // Create socket to listen for client connections
  struct addrinfo *server = setup_address(port_name);
  if (server == NULL) return 1;

  int server_socket = socket(server->ai_family, server->ai_socktype, server->ai_protocol);
  if (server_socket < 0) {
    freeaddrinfo(server);
    die("socket");
  }

  // Allow quick restart: avoid "Address already in use"
  int yes = 1;
  if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0) {
    // not fatal, but useful
    perror("setsockopt(SO_REUSEADDR)");
  }

  // Bind socket to specific port
  if (bind(server_socket, server->ai_addr, server->ai_addrlen) < 0) {
    freeaddrinfo(server);
    close(server_socket);
    die("bind");
  }

  freeaddrinfo(server);

  // Start listening for new client connections
  if (listen(server_socket, MAX_QUEUE) < 0) {
    close(server_socket);
    die("listen");
  }

  fprintf(stderr, "Server listening on port %s\n", port_name);

  while (1) {
    // Accept a new client connection, obtaining a new socket
    int conn_socket = accept(server_socket, NULL, NULL);
    if (conn_socket < 0) {
      if (errno == EINTR) continue;
      perror("accept");
      continue;
    }

    serve_client(conn_socket);
    close(conn_socket);
  }

  // Unreachable in this server, but matches your skeleton:
  close(server_socket);
  return 0;
}
