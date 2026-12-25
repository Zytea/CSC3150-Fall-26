#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>

struct addrinfo *lookup_host(char *host_name, char *port_name) {
  struct addrinfo *server;
  struct addrinfo hints;
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;        /* Includes AF_INET and AF_INET6 */
  hints.ai_socktype = SOCK_STREAM;    /* Essentially TCP/IP */

  int rv = getaddrinfo(host_name, port_name, &hints, &server);
  if (rv != 0) {
    printf("getaddrinfo failed: %s\n", gai_strerror(rv));
    return NULL;
  }
  return server;
}

static void die(const char *msg) {
  perror(msg);
  exit(1);
}

// A tiny “protocol”: send one line, read back a reply chunk, repeat.
static void run_client(int sock_fd) {
  char line[1024];
  fprintf(stderr, "Type a line to send (Ctrl+D to quit):\n> ");

  while (fgets(line, sizeof(line), stdin) != NULL) {
    size_t len = strlen(line);

    // write all bytes (handle partial writes)
    size_t off = 0;
    while (off < len) {
      ssize_t w = write(sock_fd, line + off, len - off);
      if (w < 0) {
        if (errno == EINTR) continue;
        die("write");
      }
      off += (size_t)w;
    }

    // read reply (simple echo-style: read one chunk)
    char buf[1024];
    ssize_t r = read(sock_fd, buf, sizeof(buf) - 1);
    if (r < 0) die("read");
    if (r == 0) {
      fprintf(stderr, "\nServer closed connection.\n");
      return;
    }
    buf[r] = '\0';
    printf("reply: %s", buf);

    fprintf(stderr, "> ");
  }

  fprintf(stderr, "\nEOF; exiting.\n");
}

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "Usage: %s <host_name> <port>\n", argv[0]);
    return 2;
  }

  char *host_name = argv[1];
  char *port_name = argv[2];

  // Create a socket
  struct addrinfo *server = lookup_host(host_name, port_name);
  if (server == NULL) return 1;

  int sock_fd = socket(server->ai_family, server->ai_socktype, server->ai_protocol);
  if (sock_fd < 0) {
    freeaddrinfo(server);
    die("socket");
  }

  // Connect to specified host and port
  if (connect(sock_fd, server->ai_addr, server->ai_addrlen) < 0) {
    freeaddrinfo(server);
    close(sock_fd);
    die("connect");
  }

  freeaddrinfo(server);

  // Carry out client-server protocol
  run_client(sock_fd);

  // Clean up on termination
  close(sock_fd);
  return 0;
}
