# Lec 5: System Programming — Files

## Exam Facts

- `read(fd, buf, n)` returns:
  - the bytes read, maybe **fewer than $\boldsymbol{n}$**
  - **0**: EOF
  - **$\boldsymbol{-1}$**: error, reason in `errno`
- **Short counts**: 1) EOF, 2) terminals, 3) pipes, sockets
- `open` returns the **lowest unused** fd.
  - 0, 1, 2: stdin, stdout, stderr
- `dup2(old, new)`: `new` now refers to `old`'s open file description.
- `close(fd)` removes **only the caller's fd**.
  - a description lives **until no fd in any process refers to it**

$$
\text{permission} = \text{mode}\ \&\ (\sim \text{umask})
$$

| Two fds on one file | Descriptions | Position | `write(a, "AAAA", 4);`<br>`write(b, "BB", 2);` |
|---|:-:|:-:|:-:|
| `fork()` | 1 | **shared** | `AAAABB` |
| `dup()`, `dup2()` | 1 | **shared** | `AAAABB` |
| two `open()` calls | 2 | **independent** | `BBAA` |

| State | Lives in | One per | After `fork` |
|---|---|---|:-:|
| `FILE` and its buffer | user memory | stream | copied |
| fd table | kernel | process | copied |
| CWD | kernel | process | copied |
| open file description | kernel | `open` call | **shared** |

- **stdio flushes**:
  1. stdout to a terminal: at each `'\n'`
  2. stdout to a file or pipe: when the buffer is full
  3. `stderr`: at once
  4. any stream: `fflush`, `fclose`, `exit`, return from `main`

| Question | Method |
|---|---|
| file contents after `read`, `write` | one position per description<br>`read` and `write` both advance it |
| where a `printf` line goes | find when it flushes<br>it goes to fd 1's target at that moment |
| lines printed after `fork` | unflushed buffer → copied → printed by both |
| redirect stdout | `fd = open(…)`, `dup2(fd, 1)`, `close(fd)` |
| restore stdout | `saved = dup(1)` before `dup2`<br>`fflush(stdout)`, `dup2(saved, 1)` |

## 1. Everything Is a File

- **libc**: code linked into the app, with a cleaner API. It makes the syscalls.
- The syscall interface is the **narrow waist** between many apps and many kinds of HW.
- ==**Everything is a file**==: an almost identical interface for:
  1. files on disk
  2. devices (terminals, printers, …)
  3. networking (sockets)
  4. local inter-process communication (pipes, sockets)
- Based on the syscalls `open()`, `read()`, `write()`, `close()`.
  - ==**`ioctl()`**==: custom configuration that doesn't quite fit (terminals, devices, networking)
- ==**POSIX**== (**P**ortable **O**perating **S**ystem **I**nterface, for uni**X**): an interface for app programmers.
  - created to bring order to many UNIX-derived OSes → apps are **portable**
  - standardizes the C calls, not the syscalls under them
  - partially available on non-UNIX OSes, like Windows

## 2. Files, Directories and Paths

- ==**File**==: a named collection of data in a FS.
  - POSIX file data: a **sequence of bytes** (text, binary, serialized objects, …)
  - ==**metadata**==: size, modification time, owner, security info, access control
- ==**Directory**==: a "folder" containing files and directories.
  - a ==**path**== through the directory graph **uniquely identifies** a file or directory
- Every process has a ==**current working directory (CWD)**==.
  - set with `int chdir(const char *path);`
- ==**Absolute path**==: ignores the CWD, e.g. `/home/oski/csc3150`.
- ==**Relative path**==: relative to the CWD.

| Path | Refers to `index.html` in |
|---|---|
| `index.html`, `./index.html` | the CWD |
| `../index.html` | the parent of the CWD |
| `~/index.html` | my home directory |
| `~csc3150/index.html` | user csc3150's home directory |

- `~` is **shell** syntax. `open()` takes it literally.

> [!NOTE]
>
> **Q. Putting things together: builtin/external commands + pipe.**
>
> **Single command: builtin commands in the main process; external commands in child processes.**
>
> **Multiple commands linked by pipes: all commands linked by pipes are executed in a child process.**
>
> **What happens for "cd .. | ls"? Try to think why?** *(CSCI3150 tutorial)*
>
> `ls` lists the **current** directory, and the shell **doesn't move**.
>
> 1. the shell forks one child per command, and the two run concurrently
> 2. `cd ..` changes only its own child's CWD, then that child exits
> 3. `ls` got the shell's CWD at `fork` → lists the current directory

## 3. I/O and Storage Layers

| Layer | Provides |
|---|---|
| High-level I/O | streams (buffered I/O) |
| Low-level I/O | file descriptors |
| Syscall | `open()`, `read()`, `write()`, `close()`, … |
| File system | open file descriptions<br>files, directories, indexes |
| Device driver | commands and data transfers |
| HW | disks, flash, controllers, DMA |

Above the syscall: user space. Below it: kernel space.

> [!NOTE]
>
> **Q. Why does the OS expose files as an abstraction? Name two benefits of the file abstraction from the perspective of application programmers and OS designers.** *(2026 spring midterm)*
>
> Files hide where and how data is stored behind `open`, `read`, `write`, `close`.
>
> - **Application programmers**:
>   1. simple: no blocks, no disk layout
>   2. one interface for disks, terminals, pipes, sockets
> - **OS designers**:
>   1. protection: every access goes through the kernel
>   2. FS, drivers and devices can change without changing apps

## 4. High-Level I/O: Streams

### 4.1 Opening a Stream

- ==**Stream**==: an unformatted sequence of bytes (text or binary), with a position.
- An open stream is a **pointer** to a **`FILE`** data structure.
  - `FILE` = an fd + a user-space buffer
  - `fopen` calls `open`
  - error: a **NULL** pointer

```c
FILE *fopen(const char *filename, const char *mode);
int   fclose(FILE *fp);
```

| `mode` | Binary | Opens for | File exists | File missing |
|---|---|---|---|---|
| `r` | `rb` | reading | read from the start | **`NULL`** |
| `w` | `wb` | writing | **truncated to 0** | created |
| `a` | `ab` | appending | write at the **end** | created |
| `r+` | `rb+` | reading & writing | from the start | **`NULL`** |
| `w+` | `wb+` | reading & writing | **truncated to 0** | created |
| `a+` | `ab+` | reading & appending | read from the start, write at the end | created |

- Three predefined streams, **opened implicitly** when the program starts:
  - `FILE *stdin`: normal source of input
  - `FILE *stdout`: normal output
  - `FILE *stderr`: diagnostics and errors
- All can be **redirected**.
- STDIN / STDOUT enable **composition**:
  - `cat hello.txt | grep "World!"`: `cat`'s `stdout` goes to `grep`'s `stdin`

### 4.2 Reading and Writing

```c
// character oriented
int   fputc(int c, FILE *fp);              // c, or EOF on error
int   fputs(const char *s, FILE *fp);      // >= 0, or EOF
int   fgetc(FILE *fp);                     // the next byte as an int, or EOF
char *fgets(char *buf, int n, FILE *fp);   // one line: at most n-1 chars, keeps '\n'

// block oriented: return the number of elements transferred
size_t fread(void *ptr, size_t size_of_elements,
             size_t number_of_elements, FILE *a_file);
size_t fwrite(const void *ptr, size_t size_of_elements,
              size_t number_of_elements, FILE *a_file);

// formatted
int fprintf(FILE *stream, const char *format, ...);
int fscanf(FILE *stream, const char *format, ...);
```

Copy a file, char by char:

```c
FILE* input = fopen("input.txt", "r");
FILE* output = fopen("output.txt", "w");
int c;                       // int: EOF must differ from all 256 byte values

c = fgetc(input);
while (c != EOF) {
    fputc(c, output);
    c = fgetc(input);
}
fclose(input);
fclose(output);
```

Block by block:

```c
char buffer[BUFFER_SIZE];    // 1024
size_t length;

length = fread(buffer, sizeof(char), BUFFER_SIZE, input);
while (length > 0) {                                // 0: end of file
    fwrite(buffer, sizeof(char), length, output);   // length: the last block is partial
    length = fread(buffer, sizeof(char), BUFFER_SIZE, input);
}
```

### 4.3 Errors and Positioning

- Be **thorough about checking return values!** Otherwise: intermittently buggy code.

```c
FILE* input = fopen("input.txt", "r");
if (input == NULL) {
    perror("Failed to open input file");   // prints our string and the error message
}
```

```c
int  fseek(FILE *stream, long int offset, int whence);
long ftell(FILE *stream);     // the current position
void rewind(FILE *stream);    // back to position 0
```

| `whence` | `offset` counts from |
|---|---|
| `SEEK_SET` | the beginning (position 0) |
| `SEEK_CUR` | the current position |
| `SEEK_END` | the end of the file |

> The slide's `SEEK_END` "backwards" needs a negative offset: `fseek(f, -1, SEEK_END)`.

- Positioning preserves the high-level abstraction of a uniform stream of objects.

## 5. Low-Level I/O: File Descriptors

### 5.1 Opening and Closing

```c
int open(const char *filename, int flags [, mode_t mode]);
int creat(const char *filename, mode_t mode);   // open with O_WRONLY | O_CREAT | O_TRUNC
int close(int filedes);
```

- **`int flags`**, a bit vector of:
  1. access modes: `O_RDONLY`, `O_WRONLY`, `O_RDWR`
  2. open flags: `O_CREAT` (create if missing), `O_TRUNC` (clear if not missing), …
  3. operating modes: `O_APPEND`, `O_NONBLOCK`, …
- **`mode_t mode`**, a bit vector of permission bits: read, write, execute for user, group, other.
  - read 4, write 2, execute 1 → `0644` is `rw-r--r--`
- ==**File descriptor (fd)**==: the integer `open` returns.
  - the **lowest unused** number in the process
  - error: a return $< 0$, the reason in `errno`
- ==**Open file description**==: the kernel object for **one instance of an open file**.
  - a struct with all the info about the file
  - `open` creates an entry in the **system-wide table of open files**

> [!NOTE]
>
> **Q. Why give user an integer instead of a pointer to the file description in kernel?** *(slide question)*
>
> - **Protection**: the description sits in kernel memory, out of user reach
> - **Checked index**: the int indexes the process's own fd table → it reaches only its own files
> - **Abstraction**: user code never depends on the struct's layout

```c
STDIN_FILENO    // 0
STDOUT_FILENO   // 1
STDERR_FILENO   // 2

int   fileno(FILE *stream);                        // the fd inside a FILE *
FILE *fdopen(int filedes, const char *opentype);   // a FILE * made from an fd
```

### 5.2 Reading, Writing and Seeking

```c
ssize_t read(int filedes, void *buffer, size_t maxsize);      // bytes read, 0: EOF, -1: error
ssize_t write(int filedes, const void *buffer, size_t size);  // bytes written
off_t   lseek(int filedes, off_t offset, int whence);         // the new offset
```

- `read` reads **up to** `maxsize` bytes: it **might actually read less!**
- ==**Short count**==: a successful call that transfers fewer bytes than asked:
  1. **EOF** reached during the read
  2. a **terminal**: one line at a time
  3. **pipes, sockets**: only what has arrived
- Disk files: normally only at EOF.
- `lseek` repositions the file offset **inside the kernel**.
  - independent of any position held by a high-level `FILE`

> [!NOTE]
>
> **Q. How many bytes does this program (`lowio.c`) read?** *(slide question)*
>
> ```c
>     #include <fcntl.h>
>     #include <unistd.h>
>
>     int main() {
>       char buf[1000];
>       int     fd = open("lowio.c", O_RDONLY);
>       ssize_t rd = read(fd, buf, sizeof(buf));
>       int     err = close(fd);
>       ssize_t wr = write(STDOUT_FILENO, buf, rd);
>     }
> ```
>
> `lowio.c` has 231 bytes.
>
> $$
> \begin{aligned}
> \text{bytes read} &= \min(1000, \text{size of lowio.c}) \\
> &= \min(1000, 231) \\
> &= 231
> \end{aligned}
> $$
>
> A whole file needs a loop until `read` returns 0.

> [!NOTE]
>
> **Q. Your friend tells you that they can open a file once but read it twice. Although you are skeptical, you decide to give it a try.**
>
> **Without utilizing another call to `open`, finish the following `double_read()` function. This function should read the specified file twice, storing the appended result as a duplicated, null-terminated string in the given buffer `buffer`.**
>
> **Note: You must actually `read()` the file contents twice – do not just copy the data after reading the file once!**
>
> **In the following, assume that all system calls succeed and that the buffer is big enough to hold the result. Read the file in a maximum of `CHUNK_SIZE` bytes at a time.**
>
> **While you do not necessarily need to use every line here, you are also not allowed to add semicolons to existing lines.** *(Berkeley CS162 Sp24 MT1)*
>
> ```c
>     #define CHUNK_SIZE 1024
>     void double_read(char *filename, char *buffer) {
>         int fd = open(filename, O_RDONLY);
>         int offset = 0;
>         int bytesread;
>         for (int pass = 0; pass < 2; pass++) {
>             while (1) {
>                 bytesread = read(fd, buffer + offset, CHUNK_SIZE);
>                 if (bytesread == 0) break;           // EOF
>                 offset += bytesread;                 // a short count is fine
>             }
>             lseek(fd, 0, SEEK_SET);                  // offset back to byte 0
>         }
>         *(buffer + offset) = '\0';                   // read adds no '\0'
>         close(fd);
>     }
> ```

## 6. POSIX I/O Design Patterns

- **Open before use**: access control check and setup happen here.
- **Byte-oriented**: the least common denominator.
  - the OS hides that real devices may not work this way
  - a hard drive stores data in blocks
- **Explicit close**.
- ==**Kernel buffering**==: global buffer management and caching for disks, in disk blocks.
  - **reads are buffered inside the kernel**:
    - part of making everything byte-oriented
    - the process **blocks** on the device
    - other processes run meanwhile
  - **writes are buffered inside the kernel**:
    - they complete in the background
    - `write` returns once the data is **"handed off" to the kernel**

> [!NOTE]
>
> **Q. Difference between buffer and cache** *(review session)*
>
> - ==**Buffer**==: holds data **in transit**, maybe the **only copy**
> - ==**Cache**==: a **faster copy** of data kept in slower storage
> - One region can be both: the kernel's disk blocks in memory

## 7. Other Low-Level Operations

- **Duplicating descriptors**:
  - `int dup(int old);`: a new fd, the lowest unused, on the **same** description
  - `int dup2(int old, int new);`: `new` refers to `old`'s description, closing `new` first
- **Pipes**, a channel: `int pipe(int pipefd[2]);`
  - writes to `pipefd[1]` can be read from `pipefd[0]`
- Others: 1) **file locking**, 2) **memory-mapping files**, 3) **asynchronous I/O**

> [!NOTE]
>
> **Q. Syn and not syn, block and not block.** *(review session, review list)*
>
> | I/O call | Returns | The caller gets the data |
> |---|---|---|
> | ==**Blocking**== (synchronous) | when the I/O **completes** | in the return value |
> | ==**Nonblocking**== | **at once**, with what is available | in the return value, calls again for the rest |
> | ==**Asynchronous**== | **at once** | later, the kernel **signals completion** |
>
> `read` and `write` block by default. `O_NONBLOCK` makes a pipe, socket or terminal fd nonblocking.

## 8. Low-Level vs. High-Level I/O

### 8.1 A Syscall per Call vs. a User-Space Buffer

| | Low level | High level |
|---|---|---|
| Opening returns | `int myfile = open(…);` | `FILE *myfile = fopen(…);` |
| The handle | **meaningful only to the kernel**<br>an index into the process's fd table | a `FILE` struct **in user space**<br>a **buffer** + the **fd** (`fopen()` calls `open()`) |
| Each call | **a syscall**, however small | **filters through the buffer**, may not call `read()` |
| A loop reading 4 bytes at a time | **each iteration enters the kernel** | first `fread()`: `read()` of a block (1024 bytes), returns 4<br>later calls: **bytes from the buffer** |

`read` and `fread`, in time order:

1. `fread` only: check the buffer, return the data if available
2. syscall # into `a7`, args into `a0`–`a5`, then `ecall`
3. kernel: reads the file, stores the return value in `a0`
4. get the return value from `a0`
5. `fread` only: update the buffer with excess data

### 8.2 When Output Becomes Visible

```c
write(STDOUT_FILENO, "Beginning of line ", 18);
sleep(10);
write(STDOUT_FILENO, "and end of line \n", 17);   // the first part shows 10 s earlier
```

```c
printf("Beginning of line ");
sleep(10); // sleep for 10 seconds
printf("and end of line\n");                      // everything prints at once
```

- Low-level operations on fds are **visible immediately**.
- High-level streams are **buffered in user memory**.
  - ==**line-buffered**== (flushes at `\n`): stdout to a terminal
  - ==**fully buffered**== (flushes when full): stdout to a file or pipe
  - **unbuffered**: `stderr`
- `_exit`, `exec` and a crash lose unflushed bytes.

### 8.3 Why Buffer in User Space

> [!NOTE]
>
> **Q. Topic: buffer in user space. Why buffer in user space? Why not? What are the pros and cons?** *(slide question)*
>
> - ➕
>   1. **Overhead**: syscalls are more expensive than function calls
>      - `read`/`write` byte by byte: max throughput ~10 MB/s
>      - `fgetc`: keeps up with your SSD
>   2. **Functionality**: simplifies the kernel
>      - no "read until new line" in the kernel: it's agnostic about formatting
>      - solution: a big `read`, then find the first new line in user space (`fgets`, `getline`)
> - ➖
>   1. **delayed output**: data shows up only at a flush
>   2. **lost output**: a crash discards the buffer
>   3. **two positions**: the kernel's runs ahead of the `FILE`'s
>   4. **duplicated output**: `fork` copies an unflushed buffer

> [!NOTE]
>
> **Q. Explain the difference between high-level file I/O and low-level file I/O. Give one advantage of each.** *(2026 spring midterm, Berkeley CS162 Sp23 MT1, Sp22 MT1)*
>
> | | High-level | Low-level |
> |---|---|---|
> | Interface | C library, `FILE *` (`fopen`, `fread`) | syscalls, fd (`open`, `read`) |
> | Buffer | in user space | none: every call is a syscall |
> | ➕ | fewer syscalls, formatted I/O | direct control, works on any fd |

> [!NOTE]
>
> **Q. The "high-level" file I/O interface (i.e `fopen()`, `fclose()`, `fread()`, `fwrite()`, and other associated functions) is often called the "streaming I/O interface" in contrast to the "low-level" interface (i.e. `open()`, `close()`, `read()`, `write()`).**
>
> **Why is this terminology/distinction appropriate? (Hint: start by explaining what a streaming communication pattern might is).** *(Berkeley CS162 Sp24 MT1)*
>
> - **Streaming pattern**: a long **sequential** run of reads or writes through a file, as opposed to random access.
> - The key difference: the high-level interface has a **user-space buffer**.
>   - a stream of small `fread`s or `fwrite`s → a few large `read`s or `write`s → faster
>   - pays off only for a sequential **stream**: random access leaves the buffer unused

## 9. Kernel State Behind a File Descriptor

### 9.1 From fd to Open File Description

- On a successful `open()`:
  1. a **file descriptor** (`int`) is returned to the user
  2. an **open file description** is created in the kernel
- ==**fd table**==: for each process, the kernel's mapping fd → open file description.
- On future syscalls, the kernel looks up the description using the fd.

```c
char buffer1[100];
char buffer2[100];
int fd = open("foo.txt", O_RDONLY);
read(fd, buffer1, 100);
read(fd, buffer2, 100);
```

- First `read`: the kernel **remembers** that the int it receives corresponds to foo.txt.
- Second `read`: the kernel **picks up where it left off** in the file, at byte 100.
- The **two most important things** in a description, Linux's `struct file`:
  1. **where to find the file data on disk**: `f_inode`
  2. **the current position within the file**: `f_pos`

### 9.2 Sharing After fork

```text
 Process 1                               Process 2
┌──────────────┐                        ┌──────────────┐
│ fd table     │  ┌──────────────────┐  │ fd table     │
│   0, 1, 2    │  │ foo.txt          │  │   0, 1, 2    │
│   3 ─────────┼─►│ position: 100    │◄─┼───────── 3   │
└──────────────┘  └──────────────────┘  └──────────────┘
                  open file description
```

All of this is in kernel space.

| Step | Process 1's fd 3 | Process 2's fd 3 | Position | Next |
|---|:-:|:-:|:-:|---|
| `open("foo.txt")` returns 3 | → description | | 0 | description created |
| `read(3, buf, 100)` returns 100 | → description | | 100 | |
| `close(3)` | **removed** | | | description **freed** |
| instead: `fork()` | → description | a **copy**<br>→ the **same** one | 100 | |
| **Process 1**: `read(3, buf, 100)` | → description | → description | 200 | bytes 100–199 |
| **Process 2**: `read(3, buf, 100)` | → description | → description | 300 | bytes 200–299 |
| **Process 1**: `close(3)` | **removed** | **still works** | 300 | description **alive** |

- `fork()`: the **file descriptor is copied**, the **open file description is aliased**.
- An open file description **remains alive until no file descriptors in any process refer to it**.

> The slides titled "File description is copied" mean the descriptor. The description stays aliased.

> [!NOTE]
>
> **Q. What does Unix file system (UFS) implement?** *(review list)*
>
> UNIX semantics for a file opened by several processes:
>
> - **writes to an open file are visible immediately** to other users of the same open file
> - a **shared file pointer** lets several users read and write the file concurrently

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Su20 Quiz1, Fa24 MT1, Sp25 MT1, Sp24 MT1, Fa20 MT1, Fa25 MT1)*
>
> **You read the first 10 bytes of a large file right after opening it. `fread` and `read` copy the data the same number of times on its way to your array.** ❌: `read` copies once, `fread` twice.
>
> **Not every call to `fread` must call `read` to get the file's data.** ✅: `fread` serves from its user-space buffer, calls `read` only when the buffer is empty.
>
> **A process that reads a file through a `FILE *` has the data buffered twice: in the kernel and in its own address space.** ✅: the kernel's and the `FILE`'s.
>
> **One fd number can refer to different files in different threads of a process.** ❌: threads share one fd table.
>
> **After `exec`, a process can still read and write the fds it had open, though its address space was replaced.** ✅: the fd table is kernel state.
>
> **One fd number can refer to different files in different processes.** ✅: each process has its own fd table.
>
> **A user program can't overwrite the reserved fds 0, 1 and 2 (stdin, stdout, stderr).** ❌: `dup2` reassigns them.
>
> **Open file descriptions keep track of the file offset.** ✅: `f_pos`, so successive `read`s walk through the file.
>
> **An `lseek()` in one process can change another process's writing position.** ✅: after `fork`, both fds share one description and its offset.
>
> **Right after `fork()`, the child's fd table points to duplicated open file descriptions.** ❌: the fds are copied, the descriptions aliased.

> [!NOTE]
>
> **Q. `montymole.txt` exists and is empty. All calls succeed.**
>
> ```c
>     int fd1 = open("montymole.txt", O_WRONLY);
>     int fd2 = open("montymole.txt", O_WRONLY);
>     write(fd1, "mole", 4);
>     write(fd2, "whack", 5);
>     write(fd2, "mole", 4);
>     write(fd1, "mole", 4);
>     write(fd1, "mole", 4);
> ```
>
> **What does the file hold afterwards?** *(Berkeley CS162 Fa20 MT1)*
>
> Two `open` calls → 2 descriptions → independent positions.
>
> | Step | fd1's position | fd2's position | File |
> |---|:-:|:-:|---|
> | both `open`s | 0 | 0 | empty |
> | `write(fd1, "mole", 4)` | 4 | 0 | `mole` |
> | `write(fd2, "whack", 5)` | 4 | 5 | `whack` |
> | `write(fd2, "mole", 4)` | 4 | 9 | `whackmole` |
> | `write(fd1, "mole", 4)` | 8 | 9 | `whacmolee` |
> | `write(fd1, "mole", 4)` | 12 | 9 | `whacmolemole` |
>
> **`whacmolemole`**

> [!NOTE]
>
> **Q. `file.txt` holds `15213`. All calls succeed.**
>
> ```c
>     char buf[3] = "ab";
>     int r = open("file.txt", O_RDONLY);
>     int r1 = dup(r);
>     int pid;
>     read(r, buf, 1);
>     if ((pid = fork()) == 0)
>         r1 = open("file.txt", O_RDONLY);
>     else
>         waitpid(pid, NULL, 0);
>     read(r1, buf + 1, 1);
>     printf("%s", buf);
> ```
>
> **What does this print?** *(CMU 15-213 F09)*
>
> | Step | Parent<br>`r1` | Parent<br>`buf` | Child<br>`r1` | Child<br>`buf` | Positions | Next |
> |---|:-:|:-:|:-:|:-:|:-:|---|
> | `open`: `r` → new description **X**<br>`dup`: `r1` → **X** | **X** | `ab` | | | **X** 0 | |
> | `read(r, buf, 1)` | **X** | `1b` | | | **X** 1 | |
> | `fork`: copies the fds and `buf` | **X** | `1b` | **X** | `1b` | **X** 1 | **parent** waits |
> | **child**: `r1 = open(…)`: new description **Y** | **X** | `1b` | **Y** | `1b` | **X** 1<br>**Y** 0 | |
> | **child**: `read(r1, buf + 1, 1)` | **X** | `1b` | **Y** | `11` | **X** 1<br>**Y** 1 | prints `11` |
> | **parent**: `read(r1, buf + 1, 1)` | **X** | `15` | | | **X** 2 | prints `15` |
>
> **`1115`**

> [!NOTE]
>
> **Q. `f1.txt` starts empty. How many lines does each program print?** *(UTK CS360 Sp23, Berkeley CS162 Su20 Quiz1)*
>
> ```c
>     // (1)
>     int fd = open("f1.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);
>     write(fd, "Hi\n", 3);
>     int p = fork();
>     write(fd, "Hi\n", 3);
>     close(fd);
>
>     // (2)
>     FILE *f = fopen("f1.txt", "w");
>     fprintf(f, "Hi\n");
>     int p = fork();
>     fprintf(f, "Hi\n");
>     fclose(f);
>
>     // both end with
>     if (p > 0) {
>         sleep(1);
>         execlp("cat", "cat", "f1.txt", NULL);
>     }
> ```
>
> | Program (1) | Position<br>`Hi\n`: 3 bytes | `f1.txt` |
> |---|:-:|:-:|
> | `open` | 0 | empty |
> | `write` | 3 | 1 line |
> | `fork`: shares the position<br>**each process**: `write` | 9 | 3 lines |
>
> | Program (2) | Parent's buffer | Child's buffer | Position<br>`Hi\n`: 3 bytes | `f1.txt` |
> |---|:-:|:-:|:-:|:-:|
> | `fopen` | empty | | 0 | empty |
> | `fprintf` | 1 line | | 0 | empty |
> | `fork`: copies the buffer<br>shares the position | 1 line | 1 line | 0 | empty |
> | **each process**: `fprintf` | 2 lines | 2 lines | 0 | empty |
> | **each process**: `fclose` | empty | empty | 12 | 4 lines |
>
> **(1) prints 3 lines, (2) prints 4.**

### 9.3 Redirecting stdout

`ls > out.txt`, in time order, with `open("out.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666)`:

| Step | Shell's fd 1 | Child's fd 1 | Child's fd 3 | Next |
|---|:-:|:-:|:-:|---|
| **shell**: `fork`, then `wait` | terminal | terminal | | |
| **child**: `open` returns 3 | terminal | terminal | `out.txt` | |
| **child**: `dup2(3, 1)` | terminal | `out.txt` | `out.txt` | |
| **child**: `close(3)` | terminal | `out.txt` | | the description lives on through fd 1 |
| **child**: `exec`s `ls` | terminal | `out.txt` | | the fds stay → `ls` writes to fd 1 without knowing |

- `>>`: the same steps, with `O_APPEND` in place of `O_TRUNC`.
- `<`: `dup2(fd, 0)`, the same steps on stdin.
- `2>&1`: `dup2(1, 2)` → fds 1 and 2 share one description.

```c
// lec05-fd.c, the child after fork
close(STDOUT_FILENO);                  // only the child's fd 1: the parent still prints
int fd = open("/dev/tty", O_WRONLY);   // the terminal, on the lowest unused fd: 1
```

> [!NOTE]
>
> **Q. How to restore standard output after the `dup2()`?** *(CSCI3150 tutorial)*
>
> `restore.c`:
>
> ```c
>     int fd = open("./test0.txt", O_RDWR);
>     int saved = dup(STDOUT_FILENO);    // before dup2: a 2nd fd for the terminal
>     dup2(fd, STDOUT_FILENO);           // fd 1 → test0.txt
>     printf("------dup test ends------\n");
>     close(fd);
>     fflush(stdout);                    // flush to the file first
>     dup2(saved, STDOUT_FILENO);        // fd 1 → the terminal again
>     close(saved);
> ```
>
> | 阶段 | fd 1 | fd 3 | fd 4 |
> |---|---|---|---|
> | 打开文件并保存 stdout 后 | 终端 | 文件 | 终端 |
> | `dup2(3, 1)` 后 | 文件 | 文件 | 终端 |
> | `close(3)` 后 | 文件 | 已关闭 | 终端 |
> | `dup2(4, 1)` 后 | 终端 | 已关闭 | 终端 |
> | `close(4)` 后 | 终端 | 已关闭 | 已关闭 |
>
> Without `fflush`, the line reaches the terminal at `exit`: stdout is fully buffered here.

> [!NOTE]
>
> **Q. (Multiple choices) Which of the following statements is/are correct about system call and processes?**
>
> **A. When a user process makes a system call, it requires the CPU to switch from user mode to kernel mode.**
>
> B. After calling `exec()`, a process can still access a variable that is stored in the stack before calling `exec()`.
>
> C. After a successful `fork()` system call, the newly created child process will start executing from the very first instruction of the `main()` function.
>
> D. If the standard output of a process is redirected to a file using `dup2()`, then this process can not print anything to standard output in the future. *(CSCI3150 Sp26 midterm)*
>
> - A ✅: system calls run in kernel mode
> - B ❌: `exec` replaces the whole address space
> - C ❌: the child starts at the return of `fork()`
> - D ❌: it still prints to fd 1, now the file

> [!NOTE]
>
> **Q. stdout is a terminal, no call fails, and the child's PID is 1234.**
>
> ```c
>     int main(void) {
>         printf("Starting main\n");
>         int file_fd = open("test.txt", O_WRONLY | O_TRUNC | O_CREAT, 0666);
>         int new_fd = dup(STDOUT_FILENO);
>         dup2(file_fd, STDOUT_FILENO);
>         pid_t child_pid = fork();
>         if (child_pid != 0) {
>             wait(NULL);
>             printf("In parent\n");
>         } else {
>             dup2(new_fd, STDOUT_FILENO);
>             printf("In child\n");
>         }
>         printf("Ending main: %d\n", child_pid);
>     }
> ```
>
> **Where does each line go?** *(Berkeley CS162 Sp26 MT1, Sp19 MT1)*
>
> stdout is a terminal → line-buffered: each `\n` flushes to fd 1's target at that moment.
>
> | Step | Parent's<br>fd 1 | Child's<br>fd 1 | fd 3<br>`file_fd` | fd 4<br>`new_fd` | Next |
> |---|:-:|:-:|:-:|:-:|---|
> | `printf("Starting main\n")` | terminal | | | | `Starting main` → terminal |
> | `open(…)` returns 3 | terminal | | `test.txt` | | |
> | `dup(STDOUT_FILENO)` returns 4 | terminal | | `test.txt` | terminal | |
> | `dup2(file_fd, STDOUT_FILENO)` | `test.txt` | | `test.txt` | terminal | |
> | `fork()`: copies the fd table | `test.txt` | `test.txt` | `test.txt` | terminal | stdout's buffer is empty<br>**parent** waits |
> | **child**: `dup2(new_fd, STDOUT_FILENO)` | `test.txt` | terminal | `test.txt` | terminal | |
> | **child**: both `printf`s | `test.txt` | terminal | `test.txt` | terminal | `In child` → terminal<br>`Ending main: 0` → terminal |
> | **parent**: both `printf`s | `test.txt` | | `test.txt` | terminal | `In parent` → `test.txt`<br>`Ending main: 1234` → `test.txt` |
>
> | Terminal | `test.txt` |
> |---|---|
> | `Starting main`<br>`In child`<br>`Ending main: 0` | `In parent`<br>`Ending main: 1234` |

## 10. Interfaces to File Systems

> [!NOTE]
>
> **Q. In filesystem, To describe the interfaces to file systems.** *(review session)*
>
> 1. **High-level I/O**: streams (`FILE *`), buffered in user space
> 2. **Low-level I/O**: file descriptors (`int`), one syscall per call
> 3. **Syscall**: `open`, `read`, `write`, `lseek`, `close`
> 4. **File system**: files, directories, open file descriptions
>
> File operations: create, write, read, seek, delete, truncate, open, close.
>
> Access: **sequential** (each `read` advances the position) or **direct** (`lseek` to any byte).
