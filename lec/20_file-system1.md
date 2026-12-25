# Lec 20: I/O Devices, Storage and File Systems

## Exam Facts

- ==**Device controller**==: the HW that drives a device, reached through its registers by:
  1. ==**port-mapped I/O**==: special I/O instructions
  2. ==**memory-mapped I/O**==: the registers sit in the physical address space → ordinary loads and stores
- **Data transfer**:
  - ==**programmed I/O (PIO)**==: the CPU itself copies every byte → simple HW, but the CPU is busy for the whole transfer
  - **DMA**: the controller copies the whole block → one interrupt when it is done
- ==**Device driver**==: device-specific code **in the kernel** that talks directly to its device.
  - it implements a **standard, internal interface** → the rest of the OS stays **device-neutral**
  - device-specific configuration: the `ioctl()` syscall
  - ==**top half**==: in the syscall path, **starts** the I/O, may put the thread to sleep
  - ==**bottom half**==: the **interrupt routine**, transfers the data, **wakes** sleeping threads
  - device number `<major, minor>`: ==**major**== = the driver, ==**minor**== = which of its devices
- **Life cycle of an I/O request**:
  1. **user program**: makes the syscall
  2. **kernel I/O subsystem**: can the request be satisfied already, from a cache?
     - ✅ → step 7
     - ❌ → sends it to the driver, the process waits, another one runs
  3. **driver, top half**: issues commands to the device controller
  4. **device controller**: does the I/O, **interrupts** when it completes
  5. **driver, bottom half** (interrupt handler): stores input in the driver's buffer, signals the driver
  6. **driver**: finds which I/O completed, reports it to the I/O subsystem
  7. **kernel I/O subsystem**: copies the data to the process's buffer, the process turns ready
  8. **return from the syscall**: input available or output done
- **I/O timing** for the user:
  1. ==**blocking**==: wait
  2. ==**nonblocking**==: don't wait → returns at once with the count of bytes transferred, maybe 0
  3. ==**asynchronous**==: tell me later → returns at once, the kernel notifies the user when done
- **Device types**:

| Type | Access | Interface | Examples |
|---|---|---|---|
| ==**Block device**== | blocks, random | `open`, `read`, `write`, `seek` | disks |
| ==**Character device**== | a character at a time | `get`, `put` | keyboards |
| ==**Network device**== | packets | sockets | network cards |

- ==**Raw I/O**==: access a block device as a plain **linear array of blocks**, with no FS.
  - for the OS itself (swap space) and databases, which **buffer and lock on their own**
  - ➖
    - **no OS services** on that device
- **Clocks and timers** give 1) the **current time**, 2) the **elapsed time**, 3) a **timer**: trigger operation $X$ at time $T$.
  - HW: a ==**programmable interval timer**== interrupts after a set time, once or periodically
  - uses: 1) **preemption**, 2) periodic **flushing** of dirty buffers, 3) network **timeouts**
- ==**STREAMS**== (UNIX System V): a **full-duplex** channel between a user process and a device driver.
  - structure: stream head, modules, driver end, each with a **read queue** and a **write queue**
  - they pass **messages**, with **flow control**: a queue tells its neighbor it is busy
  - ➕
    - drivers and protocols built from **reusable modules**
- **HDD**:
  - ==**track**==: a concentric circle on a surface
  - ==**sector**==: a slice of a track: the **smallest addressable unit** and the **unit of transfer**
  - ==**cylinder**==: all the tracks under the heads at one arm position
  - outer tracks are longer → **more sectors per track**, **higher bandwidth**
  - ==**LBA**== (logical block addressing): every sector has an integer address
    - the **controller** maps it to the physical position → the OS never sees the disk's structure
  - access time, in ms:
    - ==**seek**==: move the head/arm over the right track, **4–6 ms**
    - ==**rotational latency**==: wait for the sector to rotate under the head, **4–8 ms**
    - ==**transfer**==: move the sector's bits, **50–250 MB/s**, $1\ \text{MB/s} = 10^6\ \text{B/s}$

    $$
    \begin{aligned}
    \text{request time} &= \text{queueing} + \text{controller} + \text{media time}\\
    \text{media time} &= \text{seek} + \text{rotational latency} + \text{transfer}\\
    \text{rotational latency} &= \frac{1}{2} \times \frac{60\,000}{\text{RPM}}\ \text{ms, on average}\\
    \text{transfer} &= \frac{\text{block size}}{\text{transfer rate}}
    \end{aligned}
    $$

  - a read pays:
    - from a random place: seek + rotational latency + transfer
    - from the same cylinder: rotational latency + transfer
    - the next block on the same track: transfer
  - **minimize seek and rotational delays** → performance is highest with:
    1. **big sequential reads**
    2. **so much work** that requests can be **piggybacked**: the queue is reordered

| Disk scheduling | Serves next | ➕ | ➖ |
|---|---|---|---|
| **FIFO** | the oldest request | fair | random spots on the disk |
| **SSTF** | the closest request | reduces seeks | **starvation** |
| **SCAN** (elevator) | the closest in the direction of travel | no starvation<br>SSTF's short seeks | favors the middle |
| **C-SCAN** | SCAN in one direction only | fairer than SCAN | the return serves nothing |

- **Intelligence in the disk controller**:
  - ==**SMR**== (shingled magnetic recording): **overlapping tracks**, more data
    - a write corrupts the next track → hidden by **error-correcting codes**, fixed in the background
  - ==**sector sparing**==: a bad sector is remapped to a **spare sector** on the same surface
  - ==**slip sparing**==: **all** sectors up to the next spare shift by one → sequential order kept
  - ==**track skewing**==: sector numbers **offset from one track to the next** → the next sector is just arriving
- **SSD**: flash memory, where **trapped electrons** tell 1 from 0.
  - ==**SLC**== (single-level cell): 1 bit per cell, faster, **50k–100k** writes before wear-out
  - ==**MLC**== (multi-level cell): 2–3 bits per cell, **1k–10k** writes
  - ==**banks**==, accessed **in parallel** → ==**flash blocks**== of **128 or 256 KB** → ==**flash pages**== of **a few KB**

| Flash operation | Unit | Time |
|---|---|---|
| read | page | **10s of μs** |
| program: 1s → 0s | **erased** page | **100s of μs** |
| erase | whole **block** | **ms**, limited times |

- Rewriting a whole flash block in place:
  1. **erasure is very slow**: ms
  2. a block survives only about **10K erases** → heavily used blocks **wear out quickly**
  3. ==**write amplification**== ↑:

     $$
     \text{write amplification} = \frac{\text{bytes the FTL writes to flash}}{\text{bytes the OS writes to the device}}
     $$

- ==**FTL**== (flash translation layer): from the OS's **logical blocks** to flash pages, by:
  1. ==**indirection**==: a **mapping table in DRAM**, logical block # → physical page # → data moves without the OS knowing
  2. **copy-on-write**: an update goes to a **free page**, then the mapping moves, the old page turns **invalid**
  - ==**garbage collection (GC)**==: move a block's valid pages to free pages, then erase the block
  - ==**wear leveling**==: spread the erases so **no block is erased too often**

| | HDD | SSD |
|---|---|---|
| Seek, rotation | ✅: mechanical, slow | ❌ |
| Random reads | **10s of ms** | **10s of μs** |
| Writes | in place | erase before write: asymmetric |
| Parallel | ❌: one arm moves all heads | ✅: banks |
| Moving parts | ✅: brittle | ❌: light, low power, silent, shock insensitive |
| Erase limit | ❌ | ✅: ~10K per block → wears out |
| Cost | cheap, large | **$\boldsymbol{2\textbf{–}10 \times}$ disk**, smaller |

- ==**File system (FS)**==: the OS layer that turns the **block interface** of disks into **files and directories**.
  - purpose:
    1. **naming**: find a file by name, not block numbers
    2. **organization**: organize file names within directories
    3. **placement**: map files to blocks
    4. **protection**: enforce access restrictions
    5. **reliability**: keep files intact despite crashes and failures
  - **layers**, each using the one below:
    1. **application programs**
    2. **logical file system**: metadata, inodes, directories, protection
    3. **file-organization module**: logical → physical block #, free space, allocation
    4. **basic file system**: commands like "retrieve block 123", buffers and caches
    5. **I/O control**: device drivers, interrupt handlers
    6. **devices**
  - ➕
    - less complexity and redundancy: lower layers are shared by many FS types
  - ➖
    - overhead → lower performance
  - everything inside it is in whole ==**blocks**==, the **logical** transfer unit, typically **4 KB**:
    - read: fetch the block, return just the portion
    - write: fetch the block, modify the portion, write the whole block out
- ==**Volume**==: an entity containing a file system: a disk, or a partition formatted with one.
  - ==**boot control block**==: what the system needs to boot the OS from that volume, usually its first block
  - ==**superblock**== (volume control block): # of blocks, # of free blocks, block size, free-block pointers
  - ==**free bitmaps**==: 1 bit per block or inode, 1 = allocated → **track free blocks**
  - ==**inode**== (file control block), one per file → **track a file's blocks**
    - its ==**inumber**==, permissions, dates, owner, group, ACL, size
    - the data blocks or pointers to them
  - ==**directory**==: a special file of `<file_name : inumber>` mappings → **track the files in it**
    - a mapping is a directory entry, or ==**dentry**==, naming a file or **another directory**
  - **data blocks**
  - the **root partition** is the one that contains the OS, mounted at boot
  - consistency is checked **at mount time**: wrong metadata → fix it, try again
- **Critical factors in FS design**:
  1. **(hard) disk performance** → maximize sequential access, minimize seeks
  2. **open before read/write** → protection checks and lookups once, at `open`
  3. **size is determined as files are used** → files start small and grow
  4. **organized into directories** → an on-disk name lookup
  5. **carefully allocate / free blocks** → so access stays efficient
- **A file `read`, from kernel to hardware**:
  1. **determine the device holding the file**: the mount table → its driver and controller
  2. **translate the name to the device representation**: path → inumber → block number → LBA
  3. **physically read the data into a buffer**: the controller maps LBA → physical position
  4. **make the data available**: copy it from the kernel buffer to the process's buffer
  5. **return control to the process**

- **Disk I/Os**, nothing cached, $d$ directories on the path, each one block:

  $$
  \texttt{open} = 2d + 1, \qquad \texttt{read} = 3 \text{ per block whose address is in the inode}
  $$

## 1. I/O Devices

<img src="assets/lec20-io-buses.png" alt="CPU and memory on the proprietary memory bus, graphics on the general I/O bus (PCI), disks on the peripheral I/O bus (SCSI, SATA, USB)" style="zoom:30%;" />

- Buses form a **hierarchy because of cost**: the faster the bus, the more expensive.
  - memory bus (CPU, memory) → general I/O bus (PCI) → peripheral I/O bus (SCSI, SATA, USB)
- The controller's registers: read, write, control, status.
  - it may also hold **memory**, e.g. for request queues

> RISC-V has only memory-mapped I/O, e.g. xv6's UART at physical `0x10000000`.

### 1.1 Device Types

- Speeds from **0.1 B/s** to **50+ GB/s**.

> [!NOTE]
>
> **Q. Raw IO** *(review session)*
>
> Access a block device as a plain **linear array of blocks**, with no FS.
>
> - for the OS itself (swap space) and databases, which **buffer and lock on their own**
>
>   → the FS's buffering would be extra, its locking redundant or contradictory
>
> - ➖
>   - **no OS services** on that device

> [!NOTE]
>
> **Q. clocker and timer** *(review session)*
>
> Clocks and timers give 1) the **current time**, 2) the **elapsed time**, 3) a **timer**: trigger operation $X$ at time $T$.
>
> - HW: a **programmable interval timer** interrupts after a set time, once or periodically
> - uses: 1) **preemption**, 2) periodic **flushing** of dirty buffers, 3) network **timeouts**

### 1.2 Device Drivers

> [!NOTE]
>
> **Q. How do we fit devices with specific interfaces into the OS, which should remain general?** *(slide question)*
>
> A **device-neutral** OS, with all device specifics in **device drivers**:
>
> - device-specific code **in the kernel** that talks directly to its device
> - it implements a **standard, internal interface** → the rest of the OS stays device-neutral
>
>   → a new device needs only a new driver: **portability**, as with the hardware abstraction layer
> - device-specific configuration: the `ioctl()` syscall

- The top half's standard calls: `open`, `close`, `read`, `write`, `ioctl`, `strategy`.

> [!NOTE]
>
> **Q. Describe the Life Cycle of an I/O request.** *(past final)*
>
> <img src="assets/lec20-io-life-cycle.png" alt="Life cycle of an I/O request: down the left column from the user process through the kernel I/O subsystem and device driver to the device controller, then back up the right column after the interrupt" style="zoom:90%;" />
>
> Down the left: the request. Up the right: the completion.
>
> 1. **user program**: makes the syscall
> 2. **kernel I/O subsystem**: can the request be satisfied already, from a cache?
>    - ✅ → step 7
>    - ❌ → sends it to the driver, the process waits, another one runs
> 3. **driver, top half**: issues commands to the device controller
> 4. **device controller**: does the I/O, **interrupts** when it completes
> 5. **driver, bottom half** (interrupt handler): stores input in the driver's buffer, signals the driver
> 6. **driver**: finds which I/O completed, reports it to the I/O subsystem
> 7. **kernel I/O subsystem**: copies the data to the process's buffer, the process turns ready
> 8. **return from the syscall**: input available or output done

> [!NOTE]
>
> **Q. What is Stream?** *(review session)*
>
> **What is the structure of the stream?** *(review list)*
>
> **STREAMS** (UNIX System V): a **full-duplex** channel between a user process and a device driver.
>
> ```text
> user process ◄─► stream head ◄─► modules ◄─► driver end
> ```
>
> - stream head, modules, driver end, each with a **read queue** and a **write queue**
> - they pass **messages**, with **flow control**: a queue tells its neighbor it is busy
> - ➕
>   - drivers and protocols built from **reusable modules**

## 2. Storage Devices

- ==**Latency**==: the time to complete a task, **throughput** or ==**bandwidth**==: the rate of tasks.
- ==**Start-up**== or **overhead**: the time to initiate an operation.

  $$
  \text{latency}(b) = \text{overhead} + \frac{b}{\text{transfer capacity}}
  $$

- **Magnetic disks** and **flash** both **rarely become corrupted** and give **block-level random access**.

## 3. Hard Disk Drives

### 3.1 Geometry

<img src="assets/lec20-disk-geometry.png" alt="Disk geometry: platters, surfaces, tracks, sectors, heads on one arm assembly" style="zoom:35%;" />

One arm assembly moves every head at once.

### 3.2 Access Time

```text
request
  ─► queue, in the device driver   queueing time
  ─► HW controller                 controller time
  ─► disk: seek, rotate, transfer  media time
  ─► result
```

> [!NOTE]
>
> **Q. Example: Assume a disk with avg seek time of 5ms, 7200RPM.**
>
> **Assume transfer rate of 50MByte/s, block size of 4Kbyte.**
>
> **Do access patterns influence how fast can read/write to disk?** *(slide question)*
>
> ✅: 451 KB/s random vs 50 MB/s sequential.
>
> $$
> \begin{aligned}
> \text{rotation} &= \frac{60\,000\ \text{ms}}{7200} = 8.33 \approx \boldsymbol{8\ \textbf{ms}}\\
> \text{rotational latency} &= \frac{8}{2} = 4\ \text{ms}\\
> \text{transfer} &= \frac{4096\ \text{B}}{50 \times 10^6\ \text{B/s}} = 81.92\ \mu\text{s} \approx \boldsymbol{0.082\ \textbf{ms}}
> \end{aligned}
> $$
>
> | Read a block from | Time | Throughput = $\boldsymbol{\frac{4096\ \textbf{B}}{\textbf{time}}}$ |
> |---|---|---|
> | a **random place on disk** | $5 + 4 + 0.082 = 9.082$ ms | 451 KB/s |
> | a **random place in the same cylinder** | $4 + 0.082 = 4.082$ ms | 1.00 MB/s |
> | the next block **on the same track** | $0.082$ ms | 50 MB/s |
>
> > The slide's 1.03 MB/s is a slip for 1.003 MB/s.

> [!NOTE]
>
> **Q. When is disk performance highest?** *(slide question)*
>
> **Minimize seek and rotational delays**:
>
> 1. **big sequential reads**
> 2. **so much work** that requests can be **piggybacked**: the queue is reordered
>
> - OK to be inefficient when mostly idle
> - bursts: both a threat and an opportunity
> - waste space for speed ✅: e.g. bigger blocks, fewer seeks

### 3.3 Disk Scheduling

> [!NOTE]
>
> **Q. Disk can do only one request at a time; What order do you choose to do queued requests?** *(slide question)*
>
> Queue 98, 183, 37, 122, 14, 124, 65, 67 on cylinders 0–199, head at 53:
>
> | Policy | Service order | Head movement |
> |---|---|---|
> | FIFO | 98, 183, 37, 122, 14, 124, 65, 67 | $45 + 85 + 146 + 85$<br>$+ 108 + 110 + 59 + 2 = 640$ |
> | SSTF | 65, 67, 37, 14, 98, 122, 124, 183 | $(67 - 53) + (67 - 14)$<br>$+ (183 - 14) = 236$ |
> | SCAN, toward 0 | 37, 14, **0**, 65, 67, 98, 122, 124, 183 | $53 + 183 = 236$ |
> | C-SCAN, upward | 65, 67, 98, 122, 124, 183, **199**,<br>back to **0**, 14, 37 | $(199 - 53) + 199 + 37$<br>$= 382$ |
>
> <img src="assets/lec20-scan.png" alt="SCAN head trace on cylinders 0 to 183: from 53 down to 37, 14 and 0, then up through 65, 67, 98, 122, 124 to 183" style="zoom:80%;" />
>
> <img src="assets/lec20-cscan.png" alt="C-SCAN head trace on cylinders 0 to 199: from 53 up through 65, 67, 98, 122, 124, 183 to 199, a dashed return to 0, then 14 and 37" style="zoom:80%;" />
>
> Top: SCAN toward 0. Bottom: C-SCAN upward, its return dashed.
>
> - SSTF at 67: 37 is 30 away, 98 is 31
> - C-SCAN's $+\,199$: the return to 0, serving nothing

## 4. Solid-State Drives

### 4.1 Flash Operations

- **Program** turns only **1s into 0s** → a programmed page waits for its block's **erase**, back to 1s.
- A flash block is **not the OS's or the HDD's "block"**: it holds 64–256 flash pages.

| Operation | Pages 0–3 | Note |
|---|:-:|---|
| initial | `IIII` | invalid |
| `Erase()` | `EEEE` | erased: all bits 1 |
| `Program(0)` | `VEEE` | page 0 valid |
| `Program(0)` | error | a programmed page can't be reprogrammed |
| `Program(1)` | `VVEE` | page 1 valid |
| `Erase()` | `EEEE` | all pages programmable again |

- Rewriting page 0 of a full block in place: erase the block, then program page 0.

  → pages 1–3 are **lost** unless copied first

> [!NOTE]
>
> **Q. Why not just erase and rewrite new version of entire 256KB block?** *(slide question)*
>
> 1. **erasure is very slow**: ms
> 2. a block survives only about **10K erases** → heavily used blocks **wear out quickly**
> 3. a 4 KB write would program 256 KB:
>
>    $$
>    \text{write amplification} = \frac{256\ \text{KB}}{4\ \text{KB}} = 64
>    $$

### 4.2 Flash Translation Layer

- An SSD offers the **HDD's interface**: read and write 4 KB at a time.
  - inside: a **flash controller** with **DRAM**, flash chips
- The GC algorithm has a **major effect on performance**.

Two blocks of two pages (block,page): V valid, I invalid, E erased.

| Step | Mapping table | 0,0 | 0,1 | 1,0 | 1,1 |
|---|---|:-:|:-:|:-:|:-:|
| initial | | E | E | E | E |
| `Write(a0)` | a0 → 0,0 | a0 **V** | E | E | E |
| `Write(a1)` | a0 → 0,0<br>a1 → 0,1 | a0 **V** | a1 **V** | E | E |
| `Write(a1)` | a0 → 0,0<br>a1 → 1,0 | a0 **V** | a1 **I** | a1 **V** | E |
| `Write(a0)` | a0 → 1,1<br>a1 → 1,0 | a0 **I** | a1 **I** | a1 **V** | a0 **V** |
| GC: block 0 has no valid page | a0 → 1,1<br>a1 → 1,0 | E | E | a1 **V** | a0 **V** |

## 5. File Systems

### 5.1 From Storage to Files

| Layer | Unit | Address |
|---|---|---|
| I/O API, syscalls | variable-size buffer | virtual memory address |
| FS | block, typically 4 KB | logical index |
| HDD | sectors, 512 B or 4 KB | physical index |
| SSD | flash pages, 4 KB | FTL → physical block & page |

> [!NOTE]
>
> **Q. What does a layered file system include?**
>
> **What are the advantages and disadvantages of using file system layers?** *(review list)*
>
> From the top, each layer using the one below:
>
> 1. **application programs**
> 2. **logical file system**: metadata, file control blocks (inodes), directories, protection
> 3. **file-organization module**: logical → physical block #, free space, allocation
> 4. **basic file system**: commands like "retrieve block 123", buffers and caches
> 5. **I/O control**: device drivers, interrupt handlers
> 6. **devices**
>
> - ➕
>   - less complexity and redundancy: lower layers are shared by many FS types
> - ➖
>   - overhead → lower performance

- A file is:
  - to the user: durable data structures
  - at the syscall interface: a collection of **bytes** (UNIX)
  - inside the OS: a collection of **blocks**, each several **sectors**, the **physical** transfer unit

> [!NOTE]
>
> **Q. What happens if user says: "give me bytes 2 – 12?"**
>
> **What about writing bytes 2 – 12?** *(slide question)*
>
> Everything inside the FS is in **whole blocks**:
>
> - **read**: fetch the block holding those bytes, return just that portion
> - **write**: fetch the block, modify the portion, write the whole block out

### 5.2 What a File System Needs

> [!NOTE]
>
> **Q. What is volume in file system?**
>
> **What are the boot control block, volume control block and file control block?**
>
> **Which partition contains OS?**
>
> **When will file system consistency be checked?** *(review list)*
>
> - **volume**: an entity containing a file system: a disk, or a partition formatted with one
> - **boot control block**: what the system needs to boot the OS from that volume, usually its first block
> - **volume control block** (Unix: superblock, NTFS: master file table): # of blocks, # of free blocks, block size, free-block pointers
> - **file control block** (Unix: inode), one per file:
>   - inumber, permissions, dates, owner, group, ACL, size
>   - the data blocks or pointers to them
> - the **root partition** contains the OS, mounted at boot
> - consistency is checked **at mount time**: wrong metadata → fix it, try again
>   - right → add the FS to the mount table

### 5.3 Directories and Inodes

- Directory syscalls:
  - `open`, `creat`, `readdir`: traverse the structure
  - `mkdir`, `rmdir`: add, remove entries
  - `link`, `unlink` (`rm`): add, remove a name for a file
- libc reads a directory as a **stream of entries**, like `FILE *`:
  - `opendir(dirname)` → a `DIR *`
  - `readdir(dirstream)` → the next `struct dirent`, NULL at the end
  - `readdir_r`: thread-safe, fills the caller's `entry`

```text
open("/laptop/xiao/os/foo.txt")
  path ─► directory structure   name → inumber
       ─► inode (file header)   inumber → blocks
       ─► data blocks           1 block = several sectors
```

> [!NOTE]
>
> **Q. How to get the inode number?** *(slide question)*
>
> Look it up in the **directory**, a special file of `<file_name : inumber>` mappings.
>
> - a mapping is a directory entry, naming a file or **another directory**
>
>   → a path is resolved one component at a time

### 5.4 Reading a File

`/foo/bar.txt`, blocks 0–2, nothing cached, root's inumber fixed, time going down:

| Call | Disk I/Os, in order | For |
|---|---|---|
| `open` | read root inode<br>read root data<br>read foo inode<br>read foo data<br>read bar inode | root's blocks<br>foo's inumber<br>foo's blocks<br>bar's inumber<br>kept in memory |
| each `read` of block $i$ | read bar inode<br>read bar data[$i$]<br>write bar inode | where block $i$ is<br>the data<br>the last-access time |

$$
\text{disk I/Os} = 5 + 3 \times 3 = 14
$$

- The bitmaps stay untouched: a read allocates nothing.

> [!NOTE]
>
> **Q. explain the process of kernel to hardware.** *(review session)*
>
> A file `read`, in 5 steps:
>
> 1. **determine the device holding the file**: the mount table → its driver and controller
>    - by the longest matching path prefix, then the `<major, minor>` number
> 2. **translate the name to the device representation**: path → inumber → block number → LBA
>    - the inumber by directory lookup, once at `open`
>    - the block number from the inode, by the file offset
> 3. **physically read the data into a buffer**: the controller maps LBA → physical position
>    - HDD: cylinder, surface, sector
>    - SSD: the FTL's flash page
>    - skipped if the block is cached in memory
> 4. **make the data available**: copy it from the kernel buffer to the process's buffer
> 5. **return control to the process**
