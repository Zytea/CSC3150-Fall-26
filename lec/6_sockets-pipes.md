# Lec 6: System Programming — Sockets and Pipes

## Exam Facts

- **Socket** = endpoint for communication: an fd + **two queues**
  - `write` → output queue
  - `read` ← input queue
- **Byte stream** (TCP): 1) reliable, 2) in order
  - `read` gets **whatever has arrived** → loop
  - `read` **blocks** if nothing has arrived
  - `read` returns **0** after the peer's `close`
- **5-tuple**: 1) source IP, 2) destination IP, 3) source port, 4) destination port, 5) protocol
- **Server socket**: has an fd, **can't read or write**
  - `listen` once, `accept` in a loop
  - each `accept` returns a **new socket**
- **Call order**:

  ```text
  server: socket → bind → listen → accept → read/write → close
  client: socket → connect → write/read → close
  ```

| Server | Clients at once | Protection | `close(conn_socket)` in |
|---|:-:|:-:|---|
| **v1** | 1 | ❌ | server |
| **v2**: `fork` + `wait` | 1 | ✅ | child, parent |
| **v3**: `fork`, no `wait` | all | ✅ | child, parent |
| **Thread per connection** | all | ❌ | spawned thread only |
| **Thread pool** | pool size | ❌ | worker only |

- **Pipe**: write `fd[1]` → read `fd[0]`, one queue in the kernel
  - `pipe()` **before** `fork()`
  - each side **closes the end it doesn't use**

| Pipe state | Result |
|---|---|
| every write end closed | `read` returns what's left, then **0 (EOF)** |
| empty, a write end open | `read` **blocks** |
| full (64 KiB on Linux) | `write` **blocks** |
| every read end closed | `write` raises **`SIGPIPE`** |

- **Shell `a | b`**: `pipe` → `fork` → `close` → `dup2` → `execvp`

| Scope | Mechanism |
|---|---|
| Same thread | function calls |
| Across threads | shared memory |
| Parent–child processes | pipe |
| Same machine, unrelated processes | UNIX domain socket / files (named shared memory) |
| Across machines | socket |

## 1. Sharing an Open File Description

- `fork()` copies the fd and **aliases** the open file description.
- Aliasing allows **shared resources** between processes.
- Example, a shared terminal:
  - parent's and child's `printf` outputs go to the **same terminal**
  - **if one process closes stdin (0), it remains open in other processes**

## 2. Inter-Process Communication

- ==**IPC**== (inter-process communication): passing data between processes.
- Files as communication channels:
  - producer and consumer may be **distinct processes**
  - they may be **separated in time** (or not)
- Data **written once and consumed once** → a **queue** that still looks like file I/O.
- Across the world: **connected queues over the Internet**.

### 2.1 Request–Response Protocol

```c
 Client (issues requests)                               Server (performs operations)

 write(rqfd, rqbuf, buflen); ──► [ requests ] ────────► n = read(rfd, rbuf, rmax);
 ↓ wait                                                 ↓ serve request
 n = read(resfd, resbuf, resmax); ◄── [ responses ] ◄── write(wfd, respbuf, len);
```

Across a network it's the same, with both queues between the machines.

## 3. Sockets

- ==**Socket**==: an **endpoint for communication**, with **queues** to temporarily hold data.
  - one endpoint of a network connection
  - another mechanism for IPC
  - same abstraction for any network: local, or the Internet (TCP/IP, UDP/IP)
  - standardized by POSIX
- ==**Connection**==: **two sockets connected over the network** → IPC over the network.
- Looks just like a file with an fd, but corresponds to **two queues**:
  - `write` adds to the **output queue**: data for the other side
  - `read` removes from the **input queue**: data for this side
  - some operations don't work, e.g. **`lseek`**
- A **bidirectional byte stream** isn't useful on its own. Real apps may need:
  1. a **messaging** facility: partitions the stream into chunks
  2. an ==**RPC**== facility: a function call over the network
     - translates one environment to another

### 3.1 Echo Server

The client sends a line and waits. The server prints it and sends it back.

```c
void client(int sockfd) {
    int n;
    char sndbuf[MAXIN]; char rcvbuf[MAXOUT];
    while (1) {
        fgets(sndbuf, MAXIN, stdin);              /* prompt */
        write(sockfd, sndbuf, strlen(sndbuf)+1);  /* send (including null terminator) */
        memset(rcvbuf, 0, MAXOUT);                /* clear */
        n = read(sockfd, rcvbuf, MAXOUT);         /* receive */
        write(STDOUT_FILENO, rcvbuf, n);          /* echo */
    }
}

void server(int consockfd) {
    char reqbuf[MAXREQ];
    int n;
    while (1) {
        memset(reqbuf, 0, MAXREQ);
        n = read(consockfd, reqbuf, MAXREQ);      /* recv */
        if (n <= 0) return;                       /* 0: the client closed */
        write(STDOUT_FILENO, reqbuf, n);
        write(consockfd, reqbuf, n);              /* echo */
    }
}
```

### 3.2 Byte Stream

What the echo code assumes:

1. **Reliable**: write to a (TCP) socket → read from the other side. Nothing is lost.
2. **In order**: write $X$ then write $Y$ → read gets $X$, then $Y$.
3. **When ready?**
   - `read` gets **whatever is there at the time**
   - the code assumes the writing already took place
   - actually, **loop and read until we receive the terminator** (`'\0'`)
   - `read` **blocks if nothing has arrived yet**

TCP **in the kernel** provides 1 and 2.

- The stream has **no message boundaries**.
- `read` may return fewer bytes than asked: a ==**short count**==.
- `read` adds no `'\0'`.

> [!NOTE]
>
> **Q. This question concerns the relationship between socket calls at the application layer and the behavior of the transport layer.**
>
> **Consider a reliable stream (i.e., TCP) socket between application processes A and B running on two different hosts.** *(Princeton COS 461 midterm)*
>
> **(a) Suppose process A calls `send()` to send 10,000 bytes of data, and the operating system begins sending the data as a sequence of packets destined to B.**
>
> **If process A calls `close()` on the socket before the operating system finishes transmitting the data, will the remaining data be sent to B? Why or why not?**
>
> ✅: `close` only says A has **no more data to send**.
>
> - `send` returned once the bytes were in the kernel's **send buffer**
> - the OS keeps sending them, then ends the stream
>
> **(b) Suppose process A calls `close()` after the operating system has transmitted all of the outstanding data.**
>
> **What kind of packet does the operating system send in response to A’s call to `close()`?**
>
> A TCP **FIN** packet.
>
> **(c) Explain why B may need to perform multiple calls to `recv()` to receive all 10,000 bytes of data from A.**
>
> - the bytes arrive as **many packets**, at different times
> - `recv` returns **whatever has arrived**
>
> → **loop** until all 10,000 bytes are in.
>
> **(d) Suppose B’s operating system has learned that A has closed its end of the connection. Once process B has read all of the data from A, what does B’s next call to `recv()` return?**
>
> **0**: end of stream (EOF).

> [!NOTE]
>
> **Q. This server reads data from a client and echoes it back on the same socket.** *(Berkeley CS162 Sp17 MT1)*
>
> ```c
>     void server(int consockfd) {
>         char reqbuf[MAXREQ];
>         int n;
>         while (1) {
>             n = read(consockfd, reqbuf, MAXREQ);           // recv
>             n = write(consockfd, reqbuf, strlen(reqbuf));  // echo
>         }
>     }
> ```
>
> **(a) Clients send only `'\0'`-terminated strings. What can go wrong?**
>
> A **short count** can cut off the `'\0'`, and `read` adds none → `strlen` runs past the data.
>
> **(b) The data may contain `'\0'` bytes. What can go wrong?**
>
> `strlen` stops at the first one → the rest is never echoed.
>
> **(c) What fixes both?**
>
> Echo the count `read` returned: `n = write(consockfd, reqbuf, n);`

## 4. Naming and Connection Setup

| | Files | Pipes | Sockets |
|---|---|---|---|
| What | permanent objects in a structured namespace | one-way, **single queue** | two-way, **two queues** |
| Between | any processes | processes on the same (physical) machine | processes on the same or different machines |
| Opened by | `open()`: easy to name | `pipe()`, transiently<br>fds inherited from the parent | needs a namespace and a connection setup |

Socket processes can be on separate machines, with **no common ancestor**:

- **How do we name the objects we are opening?**
- **How do these completely independent programs know that the other wants to "talk" to them?**

### 4.1 Namespaces over IP

| Name | Example | |
|---|---|---|
| ==**Hostname**== | `yunmingxiao.github.io` | looked up to get the IP address |
| ==**IP address**== | `185.199.111.153` | IPv4, 32-bit integer |
| | `2606:50c0:8000::153` | IPv6, 128-bit integer |
| ==**Port number**== | `80` (http), `443` (secure web) | 16-bit integer |

| Ports | Kind | |
|---|---|---|
| 0–1023 | **"well known"** or "system" | **superuser privileges** to bind to one |
| 1024–49151 | "registered" | assigned by IANA for specific services |
| 49152–65535 ($2^{15}+2^{14}$ to $2^{16}-1$) | "dynamic" or "private" | automatically allocated as ==**ephemeral ports**== |

### 4.2 Connection Setup over TCP/IP

```text
 Client side                       Server side
 connection request:               server listening:
   1. client IP addr                 1. server IP addr
   2. client port                    2. well-known port
   3. protocol (TCP/IP)              3. protocol (TCP/IP)

 socket ── request connection ───► server socket
                                   ↓ accept()
 socket ◄════ connection ════════► new socket
```

- ==**Server socket**==: a special kind of socket.
  - **has a file descriptor**
  - **can't read or write**
- Its two operations:
  - `listen()`: start allowing clients to connect
  - `accept()`: create a **new socket for a particular client**
- The ==**5-tuple**== identifies each connection:
  1. source IP address
  2. destination IP address
  3. source port number
  4. destination port number
  5. protocol (always TCP here)
- Client port: often **"randomly" assigned** by the OS during client socket setup.
- Server port: often **"well known"**, e.g. 80 (web), 443 (secure web), 25 (sendmail).

> [!NOTE]
>
> **Q. How to `open()`? What is the namespace? How are they connected in time?** *(slide question)*
>
> - **Open**:
>   - client: `connect` to the server's (IP address, port)
>   - server: `accept` returns a new socket for that client
> - **Namespace**: hostname → IP address, plus a port number
> - **In time**:
>   1. the server must already be **listening**, on a port the client knows
>   2. the kernel **queues** connection requests
>   3. `accept` takes the next one, **blocking** if none is waiting
>   4. data waits in the socket queues, `read` **blocks** until it arrives

> [!NOTE]
>
> **Q. What is the socket in cluster communication.** *(review session)*
>
> An **endpoint for communication**. Two processes talk over a **pair of sockets**, one each.
>
> - named by **IP address + port**: `161.25.19.8:1625`
> - `127.0.0.1` (==**loopback**==): the machine the process runs on
> - two types:
>   1. connection-oriented, **TCP** (`SOCK_STREAM`)
>   2. connectionless, **UDP** (`SOCK_DGRAM`)
> - sockets move **unstructured bytes**: client and server impose the structure

## 5. Client–Server Programs

- ==**Client–server model**==: **many clients accessing a common server**.
  - file servers, web, FTP, databases
- Web server: the client sends a **request**, the server sends a **reply**.

### 5.1 Simple Server (v1)

```text
 Client                     Server
                            create server socket
                            bind it to an address (host:port)
 create client socket       listen for connection
 connect it to server ────► accept syscall() ◄──────────┐
 connection socket ◄══════► connection socket           │
 write request ───────────► read request                │
 read response ◄─────────── write response              │
 close client socket        close connection socket ────┘
                            close server socket
```

Client code:

```c
char *host_name, *port_name;
// Create a socket
struct addrinfo *server = lookup_host(host_name, port_name);
int sock_fd = socket(server->ai_family, server->ai_socktype,
                     server->ai_protocol);
// Connect to specified host and port
connect(sock_fd, server->ai_addr, server->ai_addrlen);
// Carry out client-server protocol
run_client(sock_fd);
// Clean up on termination
close(sock_fd);
```

`lookup_host` gets the server's address:

```c
hints.ai_family = AF_UNSPEC;        /* Includes AF_INET and AF_INET6 */
hints.ai_socktype = SOCK_STREAM;    /* Essentially TCP/IP */
int rv = getaddrinfo(host_name, port_name, &hints, &server);
```

Server code (v1):

```c
// Create socket to listen for client connections
char *port_name;
struct addrinfo *server = setup_address(port_name);
int server_socket = socket(server->ai_family, server->ai_socktype,
                           server->ai_protocol);
// Bind socket to specific port
bind(server_socket, server->ai_addr, server->ai_addrlen);
// Start listening for new client connections
listen(server_socket, MAX_QUEUE);   // the kernel queues requests

while (1) {
    // Accept a new client connection, obtaining a new socket
    int conn_socket = accept(server_socket, NULL, NULL);
    serve_client(conn_socket);
    close(conn_socket);
}
close(server_socket);
```

`setup_address` gets the server's own address:

```c
hints.ai_flags = AI_PASSIVE;                         /* Set up for server socket */
int rv = getaddrinfo(NULL, port, &hints, &server);   /* No address! */
```

- `AI_PASSIVE` + no host: the ==**wildcard IP**==.
- It **accepts any connections on the specified port**.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp20 MT1, Sp24 MT1, Fa26 MT1, Su20 Quiz1, Su21 MT1, Fa15 MT1, Fa20 MT1)*
>
> **One server IP address and port can serve many clients at once, even two browser tabs on one machine, and their streams never mix.** ✅: the tabs differ in **source port**.
>
> **A client talks to the server by `read` and `write` on the fd from `socket`.** ✅: after `connect`.
>
> **A server talks to a client by `read` and `write` on the fd from `socket`.** ❌: use the new fd from `accept`.
>
> **A network server calls `bind` on a socket, then calls `listen` in a loop to wait for new clients.** ❌: `listen` once, `accept` in the loop.

### 5.2 Protection: A Process per Connection (v2)

- **How could the server protect itself?** Handle each connection in a **separate process**.
  - the logic serving each request is **"sandboxed"** away from the main server process
- `fork()` **duplicates all of the parent's fds**: pointers to sockets!
- The **parent** keeps control over **accepting** new connections.
- A **new child** serves each remote client.

<img src="assets/image-20261019174304960.png" alt="image-20261019174304960" style="zoom: 33%;" />

```c
// Socket setup code elided…
listen(server_socket, MAX_QUEUE);
while (1) {
    // Accept a new client connection, obtaining a new socket
    int conn_socket = accept(server_socket, NULL, NULL);
    pid_t pid = fork();
    if (pid == 0) {                  // child: serves this client
        close(server_socket);        // it never accepts
        serve_client(conn_socket);
        close(conn_socket);
        exit(0);
    } else {                         // parent: only accepts
        close(conn_socket);          // the child has its own fd
        wait(NULL);                  // v2: wait before the next accept
    }
}
close(server_socket);
```

> [!NOTE]
>
> **Q. This server creates a new process for each client.** *(Berkeley CS162 Sp15 MT1, Su20 Quiz1)*
>
> ```c
>     for (;;) {
>         int conn_socket = accept(server_socket, NULL, NULL);
>         if (fork() == 0) {
>             close(server_socket);
>             serve_client(conn_socket);
>             exit(0);
>         } else {
>             close(conn_socket);
>         }
>     }
> ```
>
> **(a) Only the child should close the connection socket, since the parent can't know when the child is done with it.**
>
> ❌: each has its own fd and closes that.
>
> **(b) After serving $\boldsymbol{n}$ clients, how many times has the server called `socket`, `bind`, `listen`, `connect` and `accept`?**
>
> | When | `socket` | `bind` | `listen` | `connect` | `accept` | Next |
> |---|:-:|:-:|:-:|:-:|:-:|---|
> | start | 0 | 0 | 0 | 0 | 0 | setup, before the loop: `socket`, `bind`, `listen` once each |
> | setup done | 1 | 1 | 1 | 0 | 0 | each client: one pass of the loop, `accept` + 1. `connect` runs only in the client |
> | $n$ clients served | 1 | 1 | 1 | 0 | $n$ | |
>
> **(c) Is deleting `close(server_socket)` a resource leak?**
>
> ❌: the child exits soon, and the OS closes its fds.
>
> **(d) Is deleting the parent's `close(conn_socket)` a resource leak?**
>
> ✅: the parent never exits → one more open fd per connection.

### 5.3 Concurrency: No Wait in the Parent (v3)

- So far:
  - `listen` will **queue requests**
  - buffering is present elsewhere
  - but the server **waits** for each connection to terminate before serving the next
  - this is the standard **shell pattern**
- ==**Concurrent server**==: handles a new connection **before the previous client disconnects**.
  - simple: **just don't wait in the parent**
  - not so simple: child processes better **not have data races** through the FS

<img src="assets/image-20261019174804676.png" alt="image-20261019174804676" style="zoom:33%;" />

```c
} else {
    close(conn_socket);
    // wait(NULL);                   // v3: straight back to accept()
}
```

### 5.4 Thread per Connection

- Spawn a new **thread** to handle each connection.
  - **lower overhead** than spawning a process
  - the **main thread** accepts new clients without waiting for spawned threads
- **Why give up the protection of separate processes?**
  - more efficient to **create** new threads
  - more efficient to **switch** between threads
- Even more potential for **data races**:
  - through shared memory structures
  - through the FS

<img src="assets/image-20261019175246881.png" alt="image-20261019175246881" style="zoom:33%;" />

> [!NOTE]
>
> **Q. True or false, for a server that makes one thread per connection:** *(Berkeley CS162 Fa22 MT1, Fa20 MT1, Su20 Quiz1)*
>
> **Both the main thread and the new thread must close the connection socket, or the fd leaks.** ❌: one fd table, one `close` is enough.
>
> **When it is done, the new thread should also close the server socket.** ❌: the main thread could no longer `accept`.

> [!NOTE]
>
> **Q. Why is this server code potentially harmful? Hint: think about the stack.** *(CMU 15-213 F09)*
>
> ```c
>     int fd = accept(server, &clientAddr, &clientlen);
>     pthread_create(&tid, NULL, handle_request, (void *)&fd);
> ```
>
> The new thread gets the **address** of `fd`, on the main thread's stack.
>
> The next `accept` overwrites `fd`, maybe before the thread reads it → two threads serve one client.

### 5.5 Thread Pools

- Problem with a thread per connection: **unbounded threads**.
  - web site too popular → **throughput sinks**

> [!NOTE]
>
> **Q. What is the thread pool? What’s the advantages of it?** *(review list)*
>
> ==**Thread pool**==: a bounded **"pool" of worker threads**, created in advance, that **wait for work**.
>
> 1. the master thread queues each request
> 2. an idle worker takes it and serves it
> 3. no idle worker → the request waits in the queue
>
> Pool size = the **maximum number of requests served at once**.
>
> - ➕
>   1. **faster**: an existing thread serves the request
>   2. **bounded**: a burst can't exhaust CPU time or memory
>   3. **flexible**: the task is separated from creating threads

```c
master() {
    allocThreads(worker, queue);    // create the pool once
    while (1) {
        conn = AcceptCon();
        Enqueue(queue, conn);
        wakeup(queue);              // wake a sleeping worker
    }
}

worker(queue) {
    while (1) {
        conn = Dequeue(queue);
        if (conn == NULL)
            sleepOn(queue);         // queue empty: sleep until woken
        else
            ServeWebPage(conn);
    }
}
```

> [!NOTE]
>
> **Q. A thread pool queues tasks; each task `t` has a function `t->fn` and its arg `t->arg`.**
>
> **`get_task()` pops the first task, or returns NULL if the queue is empty.** *(Berkeley CS162 Fa25 MT1, Sp26 MT1)*
>
> **(a) Write the worker, with no busy waiting.**
>
> ```c
>     worker() {
>         while (1) {
>             lock(queue_mutex);
>             t = get_task();
>             while (t == NULL) {
>                 cond_wait(work_available, queue_mutex);
>                 t = get_task();
>             }
>             unlock(queue_mutex);
>             t->fn(t->arg);          // outside the lock: tasks run in parallel
>             free(t);
>         }
>     }
> ```
>
> **(b) Write `submit(t)`.**
>
> ```c
>     submit(t) {
>         lock(queue_mutex);
>         push_back(queue, t);
>         cond_signal(work_available);
>         unlock(queue_mutex);
>     }
> ```
>
> **(c) Tasks are very short and submitted often. What problem do `submit` and the workers have?**
>
> High **contention** on `queue_mutex`: threads spend their time waiting for it.
>
> **(d) A thread pool helps stop an overly popular website from crashing its servers.**
>
> ✅: fixed threads bound memory use, extra requests queue.

## 6. Pipes

A different IPC mechanism other than sockets.

> [!NOTE]
>
> **Q. What are pipes? What are the two kinds of pipes?** *(review list)*
>
> ==**Pipe**==: a **conduit** between two processes.
>
> - a **single queue** in the kernel
> - a write end and a read end
>
> | | ==**Ordinary pipe**== | ==**Named pipe**== (FIFO) |
> |---|---|---|
> | Created by | `pipe()` | `mkfifo()`: a name in the FS |
> | Direction | one-way | half-duplex on UNIX |
> | Processes | related: fds are inherited | any that open the name |
> | Lifetime | until its fds are closed | until deleted from the FS |

```c
int pipe(int pipefd[2]);   // write to pipefd[1], read from pipefd[0]
```

> [!NOTE]
>
> **Q. In UNIX, Pipes are implemented with a buffer in user space.** *(Berkeley CS162 Sp24 MT1)*
>
> ❌: `pipe()` is a syscall, and the buffer is a queue in the kernel.

### 6.1 Single-Process Pipe

```c
char *msg = "Message in a pipe.\n";
char buf[BUFSIZE];
int pipe_fd[2];
pipe(pipe_fd);
ssize_t writelen = write(pipe_fd[1], msg, strlen(msg)+1);   // write to pipe_fd[1]
printf("Sent: %s [%ld, %ld]\n", msg, strlen(msg)+1, writelen);
ssize_t readlen = read(pipe_fd[0], buf, BUFSIZE);           // read from pipe_fd[0]
printf("Rcvd: %s [%ld]\n", msg, readlen);                   // prints msg, not buf
close(pipe_fd[0]);
close(pipe_fd[1]);
```

It **could be useful for multithreaded processes**: one thread writes, another reads.

### 6.2 Channel from Parent to Child

```text
 pipe_fd[0] = 3: the read end
 pipe_fd[1] = 4: the write end

 after pipe(pipe_fd) and fork():
   parent: fd 3, fd 4 ──┐
                        ├──► one pipe in the kernel
   child:  fd 3, fd 4 ──┘

 after the parent's close(3) and the child's close(4):
   parent fd 4 ──write──► [ pipe ] ──read──► child fd 3
```

```c
// continuing from earlier
pid_t pid = fork();
if (pid != 0) {
    close(pipe_fd[0]);   // Not using this descriptor!
    ssize_t writelen = write(pipe_fd[1], msg, msglen);
    printf("Parent: %s [%ld, %ld]\n", msg, msglen, writelen);
} else {
    close(pipe_fd[1]);   // Not using this descriptor!
    ssize_t readlen = read(pipe_fd[0], buf, BUFSIZE);
    printf("Child Rcvd: %s [%ld]\n", msg, readlen);
}
```

- Call `pipe()` **before** `fork()`: the child inherits both fds.
- A pipe made after `fork` would be a separate pipe in each process.

> [!NOTE]
>
> **Q. How does the reader know EOF?** *(CSCI3150 tutorial)*
>
> `read` returns **0 (EOF)** once:
>
> 1. **every** fd of the write end is closed, in every process
> 2. the pipe is empty
>
> A reader that keeps its own write end open never sees EOF.

> [!NOTE]
>
> **Q. To pipe one program's output into another, process P1 creates a pipe, then forks P2. Which of these are true?** *(Berkeley CS162 Fa26 MT1, Sp26 MT1)*
>
> **The pipe's fds in P1 and P2 have the same numbers and refer to the same open file descriptions.** ✅: `fork` copies the fd table.
>
> P1 can safely keep its write end open while it waits for P2 to exit, if P2 closes its own write end and reads until EOF. ❌: EOF needs P1's write end closed → both hang.
>
> If P1 closes the read end and P2 the write end, P2 can pass data to P1. ❌: P1 writes, P2 reads.
>
> **It is acceptable for neither process to close any fd.** ✅: fine if no reader waits for EOF.

> [!NOTE]
>
> **Q. How to use the above systems calls to achieve inter-process communication, where some processes may run an external binary?** *(CSCI3150 tutorial)*
>
> The shell's `|`: one program's stdout feeds another's stdin.
>
> 1. `pipe()`: create the pipe, before forking
> 2. `fork()`: one child per program, each inherits both ends
> 3. `close()`: each process closes the pipe fds it doesn't use, the parent included
> 4. `dup()` / `dup2()`: put the write end at fd 1, or the read end at fd 0
> 5. `execvp()`: run the binary. It keeps fds 0 and 1.
>
> `pipeline.c` runs `seq 5 | wc -l`:
>
> ```c
> #include <sys/wait.h>
> #include <unistd.h>
>
> int main(void) {
>     char *writer[] = {"seq", "5", NULL};
>     char *reader[] = {"wc", "-l", NULL};
>     int fd[2];
>     pipe(fd);                              // 1. pipe, before fork
>     if (fork() == 0) {                     // 2. fork: child 1 runs seq 5
>         close(fd[0]);                      // 3. close the unused read end
>         dup2(fd[1], STDOUT_FILENO);        // 4. stdout → write end
>         close(fd[1]);
>         execvp(writer[0], writer);         // 5. exec
>         return 1;
>     }
>     if (fork() == 0) {                     // child 2 runs wc -l
>         close(fd[1]);                      // close the unused write end
>         dup2(fd[0], STDIN_FILENO);         // stdin ← read end
>         close(fd[0]);
>         execvp(reader[0], reader);
>         return 1;
>     }
>     close(fd[0]);                          // parent: close both ends,
>     close(fd[1]);                          // or wc never sees EOF
>     while (wait(NULL) > 0)
>         ;
>     return 0;
> }
> ```

> [!NOTE]
>
> **Q. Why pipe over socket? Why pipe over local files?** *(slide question)*
>
> Why pipe over socket:
>
> - a socket is **more general and heavier**:
>   1. connection setup
>   2. addressing (IP, port, etc.)
>   3. protocol machinery (e.g. TCP congestion control)
> - a socket is **not fork-native**: parent and child must explicitly connect
>
> Why pipe over local files:
>
> 1. files require a **pathname** (global namespace)
> 2. files are **persistent**, pipes are **ephemeral**
> 3. files require **explicit synchronization**: file offsets, locking, races
>
> A pipe is ==**fork-native**==: `pipe()` before `fork()` gives the child both ends.

## 7. Choosing an IPC Mechanism

- ==**UNIX domain socket**==: a socket on one machine, named by a path in the FS.
- ==**Named shared memory**==: a shared-memory region with a name unrelated processes can find.

> [!NOTE]
>
> **Q. What are the two methods for inter-process communication? Briefly describe them.** *(review list)*
>
> 1. ==**Shared memory**==: the processes read and write a **shared region**.
>    - **fast**: syscalls only to set it up
>    - the processes **synchronize** themselves
> 2. ==**Message passing**==: the processes exchange **messages** through the kernel.
>    - `send(message)`, `receive(message)`
>    - suits **small data** and **distributed systems**
>    - **slower**: each message is a syscall
>    - **direct** (name the process) or **indirect** (a **mailbox**)

> [!NOTE]
>
> **Q. Mailbox sharing: P1, P2, and P3 share mailbox A.**
>
> **P1, sends; P2 and P3 receive. Who gets the message?** *(textbook)*
>
> It depends on the rule the system enforces:
>
> 1. a link joins **at most two** processes → the case can't arise
> 2. only **one process at a time** may execute `receive` → that one
> 3. the **system picks** the receiver arbitrarily → it tells the sender which one

> [!NOTE]
>
> **Q. A developer wants two unrelated processes on the same machine to communicate.**
>
> **For each of the following IPC mechanisms, say whether it is appropriate; if not, explain why:** *(2026 spring midterm)*
>
> **Pipe**
>
> ❌: no name, its fds reach only related processes, via `fork`.
>
> **Socket**
>
> ✅: UNIX domain socket or `localhost`.
>
> **Shared memory**
>
> ✅: named segment (`shm_open` + `mmap`); the processes sync themselves.

> [!NOTE]
>
> **Q. What are the blocking and non-blocking send/receive? What are the possible combinations of them?** *(review list)*
>
> | | Blocking (synchronous) | Non-blocking (asynchronous) |
> |---|---|---|
> | Send | sender blocks until the message is received | sender sends and continues |
> | Receive | receiver blocks until a message is available | receiver gets a message or null |
>
> - any send with any receive: **4 combinations**
> - both blocking: a ==**rendezvous**==

## 8. Processes, Threads and Stacks

- **Everything is a file**. `open()`, `read()`, `write()`, `close()` work on:
  1. devices (terminals, printers, etc.)
  2. regular files on disk
  3. networking (sockets)
  4. local IPC (pipes, sockets)
- **Process** = address space + $\ge 1$ threads + resources
- thread = **concurrency**, address space = **protection**
  - a textbook's "process" about concurrency: the thread portion
  - a textbook's "process" about protection: the address space portion
- Every thread has **two stacks**:
  1. user-level, in the address space
  2. kernel
- Kernel stack + support: often called the ==**kernel thread**==.

> [!NOTE]
>
> **Q. Why do we switch from the user's stack to a kernel stack when we enter the kernel (e.g. for a system call)?** *(Berkeley CS162 Sp26 MT1)*
>
> The kernel can't trust the user's stack to be valid → it switches to a stack it allocated itself.
>
> **What is the advantage of associating a unique kernel stack for each user thread?**
>
> The kernel can put the thread to sleep mid-syscall: its CPU registers go into its TCB, the TCB onto a wait queue.
>
> Woken, it continues exactly where it left off, its kernel stack intact.

> [!NOTE]
>
> **Q. How to understand kernel is Muti-threaded.** *(review session)*
>
> Many threads run in the kernel at once:
>
> 1. the kernel's **own threads**: managing devices, memory, interrupts
> 2. **every user thread**, on **its own kernel stack**, during a syscall or an interrupt
>
> → the kernel must **synchronize** its shared data.

> [!NOTE]
>
> **Q. In PintOS, every "user thread" has a chunk of memory that serves as a user-level stack and that is matched one-for-one with a corresponding kernel stack in kernel-protected memory.**
>
> **What is true about this arrangement (choose all that apply)**
>
> **A. When a user-thread makes a system call that must block (e.g. a read to a file that must be retrieved from disk), the user thread can be put to sleep at any time by pushing CPU state onto its kernel stack and putting that stack onto an appropriate wait queue inside the kernel.**
>
> B. The kernel stack is often identified in figures as a "kernel thread" because it represents an independent computational entity that can run at the same time as the user thread.
>
> C. The kernel stack can grow to an arbitrary size (on demand) using virtual memory.
>
> **D. The kernel gains safety by the presence of the kernel stack because it does not have to rely on the correctness of the user's stack pointer register for correct behavior.**
>
> E. None of the above. *(Berkeley CS162 Sp24 MT1)*
>
> - A ✅: the kernel stack holds all the thread's state in the kernel → queue it, resume it later where it left off
> - B ❌: one thread, running in user mode or kernel mode, never both at once
> - C ❌: small and fixed, since the kernel never recurses deeply. Pintos: one 4 KB page, TCB included
> - D ✅: the user's SP may be invalid or too small, and other threads could corrupt a stack in user space
> - E ❌: A and D hold
