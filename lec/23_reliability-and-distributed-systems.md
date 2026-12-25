# Lec 23: Distributed Systems, RPC and NFS

## Exam Facts

- ==**Distributed system**==: processors that share no memory or clock, communicating through a network.

| | ==**Client/server model**== | ==**Peer-to-peer model**== |
|---|---|---|
| Computers | servers provide **services** to clients | each computer acts as a **peer** |
| Communication | clients make **remote procedure calls**<br>servers serve **requests** | all-way, through **gossiping** |
| Hierarchy, central point of coordination | ✅ | ❌ |

- **Promises** of distributed systems:
  1. **availability**: proportion of time the system is in functioning condition → one machine goes down, use another
  2. ==**fault tolerance**==: well-defined behavior when a fault occurs → store data in multiple locations
  3. ==**scalability**==: ability to add resources to support more work → just add machines
  4. ==**transparency**==: ability to mask the system's complexity behind a simple interface
     - of: 1) location, 2) migration, 3) replication, 4) concurrency, 5) parallelism, 6) fault tolerance
- **Challenges**: 1) **communication**, 2) **coordination**, 3) **failures**, 4) **security** (corrupted machines).
- ==**Protocol**==: an agreement on how to communicate, covering:
  1. ==**syntax**==: how a communication is **specified and structured**: the messages' format and order
  2. ==**semantics**==: what a communication **means**: the actions taken when transmitting, receiving, or when a timer expires
- ==**Serialization**== (marshalling): express an object as a sequence of bytes.
  - ==**deserialization**== (unmarshalling): rebuild the original object at the destination
  - a pointer is a **virtual address**, meaningful only in the writer's address space → write the pointed-to data
  - ==**endianness**==: the order of the **bytes** of a multi-byte integer in memory
    - ==**big endian**==: the **most** significant byte at the lowest address
    - ==**little endian**==: the **least** significant byte at the lowest address
  - different machines or languages:
    1. convert everything to and from a ==**canonical form**==, e.g. network byte order = big endian
    2. or **tag every item** with its encoding → no unnecessary conversions
- ==**RPC**== (remote procedure call): calls a procedure on a remote machine **like an ordinary function call**.
  - implemented by **request-response message passing**
  - ==**stub**==: the glue on each side, generated from definitions in an ==**IDL**== (interface definition language)
    - client stub: marshals the arguments, unmarshals the return values
    - server stub: unmarshals the arguments, marshals the return values
  - ==**binding**==: converting a user-visible name into a **network endpoint** (remote machine, port)
    - **static**: fixed at compile time
    - **dynamic**: at runtime, through a **name service**
      - ➕
        - **access control**: check who is permitted to access the service
        - **fail-over**: if a server fails, use a different one
        - **load balancing**: choose an unloaded server
  - ➖
    - **non-atomic failures**: after a timeout, the client can't tell whether the server did it → a retry may **repeat** it
    - **not performance transparent**: 1) marshalling, 2) stubs, 3) kernel crossing, 4) communication

      $$
      \text{procedure call} \ll \text{same-machine RPC} \ll \text{network RPC}
      $$

- ==**Distributed file system (DFS)**==: transparent access to files stored on a remote disk.
  - ==**mount**==: attach remote files into the local FS → a local directory refers to them
  - ==**VFS**== (virtual file system): one syscall interface for local and remote FS types **in the same naming hierarchy**
    - its 4 object types: 1) **superblock**: a mounted FS, 2) **inode**: a file, 3) **dentry**: a directory entry, 4) **file object**: a process's open file
  - ==**remote disk**==: reads and writes forwarded to the server by RPCs
    - ➕
      - the server provides a **consistent view** of the FS to multiple clients
    - ➖
      - the network is slower than local memory
      - lots of network traffic, not well pipelined
      - the server can be a bottleneck
  - **caching** at the client and the server → less network load
    - ➕
      - `open`, `read`, `write`, `close` done locally → fast
    - ➖
      - **failure**: client caches hold data not committed at the server
      - **cache consistency**: client caches not consistent with the server or each other
- **Surviving a server crash**:
  1. ==**write through**==: data on the server's disk before the reply
  2. ==**stateless protocol**==: all information required to service a request is included with the request
  3. ==**idempotent operation**==: repeating it many times is the same as executing it once
     - timeout without a reply → the client **just runs it again**, safe whatever the first attempt did
- ==**NFS**== (Network File System): an open DFS protocol: NFS clients send RPCs, the NFS server serves them.
  - three layers:
    1. **UNIX file-system interface**: `open`, `read`, `write`, `close` + file descriptors
    2. **VFS layer**: distinguishes local from remote files
    3. **NFS service layer**: implements the NFS protocol
  - its RPCs: 1) searching for a file within a directory, 2) reading a set of directory entries, 3) manipulating links and directories, 4) accessing file attributes, 5) reading and writing files
  - **stateless**: `READ(FH, offset, count)`, the client keeps the offset, no network `open()` or `close()`
    - ==**file handle (FH)**==: names a file in each request: volume ID + inumber
  - **idempotent**: re-read or re-write a block, a second `REMOVE` returns an **advisory error**
  - **write through**:
    - ➖
      - loses some of the advantages of caching
      - `write()` can take long
  - server crash, transparent to the client:
    1. **hang** until the server comes back up
    2. **return an error**: most apps don't expect it
  - ==**weak consistency**==: after one client changes a file, others may read the old version for a while
    - each client **polls** the server if its data hasn't been checked in the last **3–30 s**
    - until that timeout, it uses its cached old version
    - concurrent writers: a client can get **either version, or parts of both**
  - ➕
    - simple, highly portable
  - ➖
    - **sometimes inconsistent**
    - **doesn't scale** to many clients: polling traffic makes the server a bottleneck
- **Reads during writes**, as if all processes ran on a single system:
  - read finishes before the write starts → **old** copy
  - read starts after the write finishes → **new** copy
  - otherwise → old or new copy
  - NFS: a read starting **more than 30 s after** the write gets the new copy, else maybe a partial update

## 1. Distributed Systems

Kinds of transparency:

| Transparency | Meaning |
|---|---|
| **Location** | can't tell where resources are located |
| **Migration** | resources may move without the user knowing |
| **Replication** | can't tell how many copies of a resource exist |
| **Concurrency** | can't tell how many users there are |
| **Parallelism** | may speed up large jobs by splitting them into smaller pieces |
| **Fault tolerance** | may hide various things that go wrong |

## 2. Message Passing

> [!NOTE]
>
> **Q. How do you actually program a distributed application?** *(slide question)*
>
> **Message passing** through a ==**mailbox (mbox)**==: a temporary holding area for messages.
>
> - `Send(message, mbox)`
> - `Receive(buffer, mbox)`

## 3. Data Representation

### 3.1 Simple Data Types

```c
uint32_t x;
FILE *f = fopen("foo.txt", "w");
fprintf(f, "%u", x);                 // 1. text: decimal digits
fwrite(&x, sizeof(uint32_t), 1, f);  // 2. binary: memory bytes
```

- Neither is wrong, but **sender and receiver must be consistent**.

> [!NOTE]
>
> **Q. What order are the bytes of a multi-byte integer stored in physical memory?** *(slide question)*
>
> **Endianness**: the order of the **bytes** of a multi-byte integer in memory.
>
> | | At the lowest address | Processors |
> |---|---|---|
> | **Big endian** | **most** significant byte | Motorola 68000, PowerPC, Sun SPARC, IBM S/390 |
> | **Little endian** | **least** significant byte | Intel x86, x86-64, DEC VAX, RISC-V (as in xv6, QEMU) |
> | Bi-endian | either | Alpha, ARM, IA-64, MIPS |
>
> A byte string has no endianness: its bytes are in order on every machine.

`endian.c` on a little-endian machine:

```c
int val = 0x12345678;
printf("val = %x\n", val);
for (int i = 0; i < sizeof(val); i++)  // low address first
    printf("val[%d] = %x\n", i, ((uint8_t *) &val)[i]);
```

```bash
$ ./endian
val = 12345678
val[0] = 78
val[1] = 56
val[2] = 34
val[3] = 12
```

### 3.2 Complex Objects

> [!NOTE]
>
> **Q. Consider `word_count_t` of Homework 0 and 1 … Each element contains:**
>
> - **An `int`**
> - **A pointer to a string (of some length)**
> - **A pointer to the next element**
>
> **`fprintf_words` writes these as a sequence of lines (character strings with `\n`) to a file stream.**
>
> **What if you wanted to write the whole list as a binary object (and read it back as one)?**
>
> **(a) How do you represent the string?** *(slide question)*
>
> Its **length, then its characters**.
>
> **(b) Does it make any sense to write the pointer?**
>
> ❌: a pointer is a **virtual address**, meaningful only in the writer's address space.
>
> → write the pointed-to data, the elements in list order, and rebuild the pointers on reading

- Common formats: **JSON**, **XML** and **Protocol Buffers**, plus lots of ad-hoc formats.

## 4. Remote Procedure Call

### 4.1 Stubs

```text
Machine A
┌─────────────────┐  1 call   ┌────────┐  3 send    ┌─────────┐
│ client (caller) ├──────────►│ client ├───────────►│ packet  │
│ r = f(v1, v2);  │◄──────────┤ stub   │◄───────────┤ handler │
└─────────────────┘ 12 return └────────┘ 10 receive └──┬───▲──┘
                            2 bundle args              │   │
                         11 unbundle ret vals          │   │
╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌ network ╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌│╌╌╌│
Machine B                                              │   │
┌─────────────────┐  6 call   ┌────────┐  4 receive ┌──▼───┴──┐
│ server (callee) │◄──────────┤ server │◄───────────┤ packet  │
│ res_t f(a1, a2) ├──────────►│ stub   ├───────────►│ handler │
└─────────────────┘  7 return └────────┘  9 send    └─────────┘
                          5 unbundle args
                          8 bundle ret vals
```

Steps 1–6 carry the request, 7–12 the reply. Bundling is marshalling.

| Procedure call | RPC |
|---|---|
| parameters | request message |
| result | reply message |
| name of the procedure | passed in the request message |
| return address | `mbox2`: the client's return mailbox |

### 4.2 Cross-Platform Issues and Binding

> [!NOTE]
>
> **Q. What if client/server machines are different architectures/ languages?** *(slide question)*
>
> 1. convert everything to and from a **canonical form**, e.g. network byte order = big endian (`htonl`, `ntohl`)
> 2. or **tag every item** with its encoding → no unnecessary conversions

> [!NOTE]
>
> **Q. (a) How does client know which mbox (destination queue) to send to?** *(slide question)*
>
> Translate the service's name into a **network endpoint** (remote machine, port): **binding**.
>
> - **static**: fixed at compile time
> - **dynamic**: at runtime, through a **name service** (most RPC systems)
>
> **(b) Why dynamic binding?**
>
> - **access control**: check who is permitted to access the service
> - **fail-over**: if a server fails, use a different one
>
> **(c) What if there are multiple servers?**
>
> Load balancing at binding time:
>
> - choose an unloaded server **for each new client**
> - or the same mbox with a router-level redirect → an unloaded server **for each new request**
>   - only if **no state** is carried from one call to the next
>
> **(d) What if multiple clients?**
>
> Put the address of a **client-specific return mbox** in the request.

### 4.3 Non-Atomic Failures and Performance

- More failure modes than on one machine:
  - a user-level bug crashes an address space
  - a machine failure or kernel bug fails all processes on that machine
  - a machine is compromised by a malicious party

| The client times out after | Server did it |
|---|---|
| a lost request | ❌ |
| a server crash before executing | ❌ |
| a server crash after executing | ✅ |
| a lost reply | ✅ |

- Inconsistent views → **distributed transactions**, e.g. **2PC** (two-phase commit): all machines commit, or none.
- **Caching** helps the performance, but may make failure handling even harder.

## 5. Distributed File Systems

### 5.1 Mounting and VFS

- Mounting: `/users/jane/prog/foo.c` on a laptop is `/prog/foo.c` on server `fs.cs.berkeley.edu`.

| Naming | Filename | Location transparency |
|---|---|---|
| [hostname, localname] | includes the server | ❌ |
| global name space | unique in the "world" | ✅ |

> [!NOTE]
>
> **Q. Describe the structure of VFS.** *(review list)*
>
> **VFS**: a virtual abstraction of the FS, as in Linux (also virtual filesystem switch).
>
> - one syscall interface for local and remote FS types **in the same naming hierarchy**
> - separates generic FS operations from each type's implementation
> - its 4 object types, those of the Unix FS: 1) superblock, 2) inode, 3) dentry, 4) file object
>   - each points to a function table that its FS type implements
>   - the inode object is the textbook's ==**vnode**==: an inode, or a network file's details
>
> ```text
> fd ──► file object ──► dentry ────────► inode ──► superblock
>        open file       directory entry  one file  mounted FS
> ```
>
> Several opens share a dentry, several names (hard links) share an inode.
>
> - An FS may need to fit the model by **faking it**.
>   - FAT has no inodes → the VFS builds inode objects from its directory entries

### 5.2 Remote Disk and Caching

> [!NOTE]
>
> **Q. Remote Disk: Reads and writes forwarded to server. Problems?** *(slide question)*
>
> **Performance**:
>
> 1. the network is slower than local memory
> 2. lots of network traffic, not well pipelined
> 3. the server can be a bottleneck

### 5.3 Stateless Protocols

- HTTP is stateless too: **cookies** sent with each request simulate a session.
- Storing to a memory address: `x = 5` is idempotent, `x = x + 1` is not.

> [!NOTE]
>
> **Q. (a) What if the server crashes?**
>
> **Can client wait until it comes back and just continue making requests?** *(slide question)*
>
> ❌: changes in the server's buffer cache but not on disk are **lost**.
>
> → **write through**: data on the server's disk before the reply
>
> **(b) What if there is shared state across RPCs?**
>
> - **Client opens file, then does a seek**
> - **Server crashes**
> - **What if client wants to do another read?**
>
> The server lost the open file and its offset → the read can't continue.
>
> → **stateless** protocol: each read carries the file and the offset
>
> **(c) Similar problem: What if client removes a file but server crashes before acknowledgement?**
>
> The client can't tell whether the file was removed.
>
> → **idempotent** operations: the client just sends the remove again

## 6. NFS

### 6.1 Layers and Architecture

> [!NOTE]
>
> **Q. (a) What is NFS? Is it a client-server file sharing protocol?** *(review list)*
>
> **NFS**: an open DFS protocol.
>
> ✅: NFS clients send RPCs, the NFS server serves them.
>
> **(b) What is NFS architecture?**
>
> Three layers:
>
> 1. **UNIX file-system interface**: `open`, `read`, `write`, `close` + file descriptors
> 2. **VFS layer**: distinguishes local from remote files
>    - calls the NFS protocol procedures for remote requests
> 3. **NFS service layer**: implements the NFS protocol
>
> <img src="assets/lec23-nfs-architecture.png" alt="NFS architecture: the client's system-calls interface and VFS interface dispatch to other file systems, the local UNIX file system, or the NFS client, which reaches the server's NFS server, VFS interface and UNIX file system through RPC/XDR and the network" style="zoom:45%;" />
>
> A remote request passes through the VFS of both machines, linked by RPCs.
>
> - The RPCs marshal into **XDR** (external data representation): NFS's canonical form.

### 6.2 NFS Protocol and Write Through

> [!NOTE]
>
> **Q. What operations does the NFS procedures support?** *(review list)*
>
> **NFS protocol**: RPCs for file operations on the server:
>
> 1. searching for a file within a directory
> 2. reading a set of directory entries
> 3. manipulating links and directories
> 4. accessing file attributes
> 5. reading and writing files
>
> Each request names its file by a **file handle (FH)**: volume ID + inumber.
>
> | NFSv2 procedure | Arguments | Returns |
> |---|---|---|
> | `GETATTR` | FH | attributes |
> | `SETATTR` | FH, attributes | – |
> | `LOOKUP` | directory FH, name | FH, attributes |
> | `READ` | FH, offset, count | data, attributes |
> | `WRITE` | FH, offset, count, data | attributes |
> | `CREATE` | directory FH, name, attributes | FH, attributes |
> | `REMOVE` | directory FH, name | – |
> | `MKDIR` | directory FH, name, attributes | FH, attributes |
> | `RMDIR` | directory FH, name | – |
> | `READDIR` | directory FH, count of bytes, cookie | directory entries, cookie for more |

- **NFSv2**: every write persisted before the reply.
- **NFSv3**: **close-to-open consistency**.
  - `close` sends the client's writes to the server
  - `open` checks the server for a newer version

> The slide writes "NSFv3: open-to-close consistency".

### 6.3 Statelessness and Idempotence

> [!NOTE]
>
> **Q. What about “remove”?** *(slide question)*
>
> NFS does it twice: the second returns an **advisory error** (no such file), but the state is the same.

Reading a file, the client keeps the offset:

```text
client                                    server
fd = open("/foo", ...);
├─ 1 LOOKUP(root dir FH, "foo") ───────────►│
│◄─ 2 foo's FH + attributes ────────────────┤
read(fd, buffer, MAX);
├─ 3 READ(FH, offset = 0, count = MAX) ────►│
│◄─ 4 data ─────────────────────────────────┤
read(fd, buffer, MAX);
├─ 5 READ(FH, offset = MAX, count = MAX) ──►│
│◄─ 6 data ─────────────────────────────────┤
```

1. `open` looks up `foo` in the root directory
2. the server returns foo's FH → the client stores it and position 0 in its open file table, under a new fd
3. `read` sends the FH and the position as the offset
4. the server maps FH → inode and offset → block, returns the data
   - the client's position becomes `MAX`
5. the next `read` sends offset `MAX`
6. the server returns the next data
   - the client's position becomes `2 * MAX`

→ a server crash between 4 and 5 loses nothing: request 5 carries the FH and the offset.

### 6.4 Failure Model

> [!NOTE]
>
> **Q. Failure Model: Transparent to client system.**
>
> **Is this a good idea? What if you are in the middle of reading a file and server crashes?** *(slide question)*
>
> ✅ for a short crash: stateless + idempotent → the client retries until the server is back.
>
> ❌ for a long one, NFS provides both options:
>
> 1. **hang** until the server comes back up: a hard mount
> 2. **return an error**: a soft mount
>    - most apps don't know they are talking over a network → they don't expect it

### 6.5 Cache Consistency

> [!NOTE]
>
> **Q. The lecture states that NFS uses weak consistency. Explain what this means. In your answer:**
>
> - **describe how clients learn that a file has changed**
> - **explain why a client may temporarily read stale data**
> - **explain what may happen if multiple clients write the same file concurrently** *(2026 spring midterm, slide question)*
>
> **Weak consistency**: after one client changes a file, others may read the old version for a while.
>
> **How clients learn of changes**: each client **polls** the server if its data hasn't been checked in the last **3–30 s**.
>
> ```text
> client 1           server            client 2
> cache F1:V1                       cache F1:V2
> │                     │◄── 1 write(F1:V2) ──┤
> │                     ├── 2 ACK ───────────►│
> │                cache F1:V2                │
> │ reads get V1        │                     │
> ├── 3 F1 still ok? ──►│
> │◄── 4 No: (F1:V2) ───┤
> cache F1:V2
> ```
>
> 1. client 2 writes V2 through to the server
> 2. the server acknowledges
> 3. client 1's timeout expires → it asks whether F1 is still ok
> 4. no → client 1 gets V2
>
> **Stale reads**: until that timeout, a client uses its cached old version.
>
> - the write reaches the server at once
> - the stateless server doesn't track who caches the file → it can't tell them
>
> **Concurrent writers**: a client can get **either version, or parts of both**: completely arbitrary.
>
> - no locking, and each `write` reaches the server as separate WRITE RPCs, which interleave

> [!NOTE]
>
> **Q. (a) What sort of cache coherence might we expect?**
>
> **i.e. what if one CPU changes file, and before it’s done, another CPU reads file?**
>
> **Example: Start with file contents = “A”** *(slide question)*
>
> ```text
> C1:  [   gets A   ][  Write B  ]     [gets parts of B or C]
> C2:     [ gets A or B ][  Write C  ]
> C3:                             [gets parts of B or C]
> Time ─────────────────────────────────────────────────────►
> ```
>
> - a read that overlaps a write can get either version
> - writes B and C overlap → the file holds parts of B or C
>
> **(b) What would we actually want?**
>
> The system behaving **exactly as if all processes ran on a single system**:
>
> - read finishes before the write starts → **old** copy
> - read starts after the write finishes → **new** copy
> - otherwise → old or new copy
>
> **NFS**: a read starting **more than 30 s after** the write gets the new copy, else maybe a partial update.
>
> ```text
> C1:  [   gets A   ][  Write B  ]
> C2:         [      gets A      ]  [   gets A or B   ]
> C3:       [       gets A       ]     [      gets B      ]
> Time ─────────────────────────────────────────────────────►
> ```
>
> Both second reads start after the write finished:
>
> - C2 reads just after it, before its cached copy is refreshed → A or B
> - C3 reads later, after the refresh → B
