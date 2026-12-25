# Lec 21: Inodes, FFS, FAT and NTFS

## Exam Facts

- **Allocation**: how a file's blocks are laid out and found.

| Allocation | A file's blocks | Block $i$ found by | Random<br>access | External<br>fragmentation |
|---|---|---|:-:|:-:|
| ==**Contiguous**== | one run of blocks | start block $+\ i$ | ✅ | ✅ |
| ==**Linked**== | each block points to the next | $i$ pointers, one disk read each | ❌ | ❌ |
| **FAT** | linked, the pointers in one table | $i$ entries of the cached FAT | ❌ | ❌ |
| ==**Indexed**== | an index block of pointers,<br>in Unix the inode | its pointer $i$ | ✅ | ❌ |
| **Extents**, NTFS | several runs (start, length) | the extent holding block $i$ | ✅ | little |

- **Contiguous allocation** has the best performance in most cases: fast sequential and random access.
  - stores only the **start block** and the **length**
  - ➖
    - finding space, knowing the file size in advance, external fragmentation → compaction
- ==**Unix inode**==: a file's metadata and a **multi-level tree** of block pointers.
  - ==**direct pointers**==, $D = 12$: small files, one read per block
  - ==**indirect pointers**==, single, double, triple: a block that holds only pointers, paid only by large files
    - $P = \frac{\text{block size}}{\text{pointer size}}$ pointers per indirect block
  - disk reads for logical block $b$, counted from 0, the inode itself read at `open`:

  $$
  \text{disk reads for block } b = \begin{cases} 1, & b < D \\ 2, & D \le b < D + P \\ 3, & D + P \le b < D + P + P^2 \\ 4, & D + P + P^2 \le b < D + P + P^2 + P^3 \end{cases}
  $$

  - inode not in memory → **+1** read: the inode's block

  - byte $a$ of the file:

    $$
    b = \left\lfloor \frac{a}{\text{block size}} \right\rfloor \qquad \text{offset} = a \bmod \text{block size}
    $$

  - double indirect, $r = b - D - P$:

    $$
    \text{first index} = \left\lfloor \frac{r}{P} \right\rfloor \qquad \text{second index} = r \bmod P
    $$

  - max file size, the 4 regions added up:

  $$
  S_{\max} = \text{block size} \times (D + P + P^2 + P^3)
  $$

  - 4 KB blocks, 4 B pointers → $P = 1024$:

    $$
    \begin{aligned}
    \text{direct} &= 12 \times 4\ \text{KB} = 48\ \text{KB}\\
    \text{single indirect} &= 1024 \times 4\ \text{KB} = 4\ \text{MB}\\
    \text{double indirect} &= 1024^2 \times 4\ \text{KB} = 4\ \text{GB}\\
    \text{triple indirect} &= 1024^3 \times 4\ \text{KB} = 4\ \text{TB}
    \end{aligned}
    $$

- **Free bitmap**: bit $i$ for block $i$
  - the lecture's: **1 = allocated**
  - the textbook's: **1 = free**
- **Locating inode $i$**, $k = \frac{\text{block size}}{\text{inode size}}$ inodes per block:

  $$
  \text{block}\ \#\ \text{in the inode table} = \left\lfloor \frac{i}{k} \right\rfloor \qquad \text{offset} = (i \bmod k) \times \text{inode size}
  $$

- **File attributes**: 1) **name**, 2) **identifier**, 3) **type**, 4) **location**, 5) **size**, 6) **protection**, 7) **time, date, user ID**.
  - Unix: the directory entry holds the name and the identifier (inumber), the inode the rest
  - types of access: 1) read, 2) write, 3) execute, 4) append, 5) delete, 6) list
  - Unix protection: 9 bits, (user, group, others) $\times$ (read, write, execute)
    - ==**setuid**==, ==**setgid**==: execute with the owner's, the group's permissions
- ==**FFS**== (Berkeley Fast File System): the Unix inode with **disk-aware** placement.
  - ==**block group**==: a slice of the volume with its own inodes, bitmap and data blocks
    - inodes **close to their data**, a **directory and its files** in the same group → few seeks
  - ==**first-free allocation**==: a growing file takes the next free blocks in the bitmap, else a new range
    - few little holes at the start, **big sequential runs** at the end of a group
    - keep **10% or more free** in each group
  - rotational delay: the next block has passed while the CPU processed the last one → **1 revolution per block**
    1. ==**skip-sector positioning**== (interleaving): a file's blocks on every other block of a track
    2. ==**read-ahead**==: read the next block before the app asks, into the disk's **track buffer**
  - ➕
    - efficient storage for small **and** large files
    - locality for small and large files, and for metadata and data
    - no defragmentation needed
  - ➖
    - **tiny files**: 1 byte takes an inode and a data block
    - inefficient encoding of a mostly contiguous file: one pointer per block
    - 10–20% of space reserved against fragmentation
- ==**FAT**== (file allocation table): **one entry per data block**, stored on disk.
  - a file's entries form a **linked list**: each holds the index of the next block, the last an end-of-file mark
  - ==**file number**== = index of the file's first block
  - ➕
    - **simple**: first block in $O(1)$, good sequential access
    - reasonably good for small files
    - **faster random access** than plain linked allocation: the FAT can be **cached** in memory
    - **whole blocks hold data**: no pointer inside a data block
    - **simple allocation**: free blocks are marked in the same table
    - **quick format**: only mark the FAT entries free
  - ➖
    - **random access** still $O(N)$ → not great for big files
    - high fragmentation: a file's blocks scatter → many seeks
  - a directory is a linked list of `<file_name: file_number>` entries → **linear search**
    - **file attributes live in the directory entry**, the root directory in **block 2**
- ==**NTFS**==: variable-length ==**extents**==, each a contiguous run of disk blocks (start, length).
  - ==**MFT**== (master file table): one record per file, a sequence of `<attribute: value>`: its metadata and:
    - small file: the data itself, **resident**
    - medium file: a list of extents
    - large or fragmented file: pointers to more MFT records
  - directories are **B-trees**, a hard link = another file name attribute in the MFT record
- A single directory for all files has 2 problems:
  1. ==**naming**==: two users can't give different files the same name, and one file can't have several names
  2. ==**grouping**==: no logical grouping of files by property
- ==**Link**==: another name (pointer) for a file, **resolving** it follows the pointer.
  - ==**hard link**==: another directory entry for the same inode
    - the file lives on while its ==**link count**== $> 0$
    - never across file systems, nor to a directory: could form cycles
  - ==**symbolic link**==: a file whose data is a pathname, followed at `open`
    - the target need not exist, may be a directory or in another file system
    - the target removed → the link **dangles**
- **Dangling pointers**, when a shared file is deleted through one name:
  1. ==**backpointers**==: the file records all names pointing to it, so all are deleted with it
  2. ==**entry-hold count**==: delete the file only when its count of names reaches 0
- **No cycles** in a directory graph:
  1. links only to **files**, not subdirectories
  2. **garbage collection** of unreachable files
  3. a **cycle detection** algorithm on every new link

## 1. Unix Inode Structure

- Workload measurements:
  1. **most files are small**
  2. **most bytes are in large files**

  → one layout must serve both
- The file number indexes an **array of inodes**.
  - each inode holds a file's metadata and a **multi-level tree** of block pointers (BSD 4.1)

<img src="assets/lec21-inode.png" alt="Inode array; one inode holds file metadata, 12 direct pointers to data blocks, an indirect pointer, a double indirect pointer and a triple indirect pointer, reaching 48 KB, +4 MB, +4 GB and +4 TB of data blocks" style="zoom:40%;" />

An inode from the inode array: metadata, 12 direct pointers, then trees of 1, 2 and 3 levels of indirect blocks.

> [!NOTE]
>
> **Q. What are the types of access in file system.** *(review list)*
>
> 6 types: 1) read, 2) write, 3) execute, 4) append, 5) delete, 6) list.

> [!NOTE]
>
> **Q. Calculation of index allocation** *(review session, slide question)*
>
> **Assume 4KB blocks.**
>
> **(a) What is the maximum size of a file with only direct pointers?**
>
> **What is the maximum size of a file with one indirect pointer?**
>
> **What is the maximum size of a file with double indirect pointers?**
>
> $$
> \begin{aligned}
> \text{direct only} &= 12 \times 4\ \text{KB} = \textbf{48 KB}\\
> \text{+ single} &= 48\ \text{KB} + 1024 \times 4\ \text{KB} \approx \textbf{4.05 MB}\\
> \text{+ double} &= 48\ \text{KB} + 4\ \text{MB} + 1024^2 \times 4\ \text{KB} \approx \textbf{4.004 GB}
> \end{aligned}
> $$
>
> > The slide's 4.6 GB is a slip for $\approx 4.0$ GB.
>
> **(b) Sample file in multilevel indexed format: 12 direct ptrs, 4K blocks. How many accesses for block #23 (assume file header accessed on open)? How about block #5? Block #1100?**
>
> Direct: blocks 0–11. Single indirect: 12–1035. Double indirect: from 1036.
>
> | Block | Region | Accesses |
> |:-:|---|:-:|
> | #5 | direct | **1**: data |
> | #23 | single indirect | **2**: indirect block, data |
> | #1100 | double indirect | **3**: double indirect block, indirect block, data |

> [!NOTE]
>
> **Q. Draw the logical view of index table for indexed allocation.** *(review list)*
>
> - **Indexed allocation**: each file has an **index block** of pointers to its data blocks.
>
> ```text
> directory      index block 19    disk
> jeep │ 19 ───► ┌────┐
>                │  9 ├──► block 9    file block 0
>                │ 16 ├──► block 16   file block 1
>                │  1 ├──► block 1    file block 2
>                │ 10 ├──► block 10   file block 3
>                │ 25 ├──► block 25   file block 4
>                │ -1 │    unused
>                └────┘
> ```
>
> - ➕
>   - random access, no external fragmentation
> - ➖
>   - the index block's space and reads

> [!NOTE]
>
> **Q. In this assignment, each inode contains 10 direct block pointers, 1 singly-indirect block pointer, and 2 doubly-indirect block pointers. Assume `BSIZE` = 1024 bytes and that each disk block address occupies 4 bytes.**
>
> **Consider the following zero-based logical block numbers: 266, 65,801, and 65,802.** *(HW4)*
>
> **1. For each logical block number, identify the inode address entry (`ip->addrs[i]`) used to locate it.**
>
> $\frac{1024}{4} = 256$ addresses per indirect block:
>
> | `addrs[i]` | Logical blocks |
> |---|---|
> | `addrs[0]`–`addrs[9]`: direct | 0–9 |
> | `addrs[10]`: singly-indirect | $10$ to $10 + 256 - 1 = 265$ |
> | `addrs[11]`: 1st doubly-indirect | $266$ to $266 + 256^2 - 1 = 65{,}801$ |
> | `addrs[12]`: 2nd doubly-indirect | $65{,}802$ to $65{,}802 + 256^2 - 1 = 131{,}337$ |
>
> - 266, 65,801 → **`addrs[11]`**
> - 65,802 → **`addrs[12]`**
>
> **2. For each logical block number, explain how to locate its data block, giving the relevant index or indices within the indirect blocks. Show your calculations.**
>
> In a doubly-indirect region:
>
> $$
> \begin{gathered}
> r = b - \text{the region's first block}\\
> \text{1st index} = \left\lfloor \frac{r}{256} \right\rfloor, \qquad \text{2nd index} = r \bmod 256
> \end{gathered}
> $$
>
> | $b$ | $r$ | 1st index | 2nd index |
> |---|---|:-:|:-:|
> | 266 | $266 - 266 = 0$ | 0 | 0 |
> | 65,801 | $65{,}801 - 266 = 65{,}535$ | 255 | 255 |
> | 65,802 | $65{,}802 - 65{,}802 = 0$ | 0 | 0 |
>
> To read $b$:
>
> 1. `addrs[i]` → the 1st-level index block
> 2. its entry at the 1st index → the 2nd-level index block
> 3. its entry at the 2nd index → the data block
>
> **3. Explain why the revised inode supports at most 131,338 data blocks without increasing the total number of inode address entries.**
>
> $$
> 10 + 256 + 2 \times 256^2 = 10 + 256 + 131{,}072 = 131{,}338
> $$
>
> Still 13 entries: 2 direct entries, 1 block each, became doubly-indirect entries, $256^2 = 65{,}536$ blocks each.
>
> > xv6's original inode: 12 direct + 1 singly-indirect = $12 + 256 = 268$ blocks.

## 2. Creating a File

- Inodes sit in an **inode table**.
  - bitmaps record the **free inodes** and the **free blocks**
- Creating a file: find a free inode, then free data blocks.

`/os/yunming.txt` (60 KB), 4 KB blocks, 256 B inodes → 16 inodes per block:

```text
┌───────┬────────┬────────┬────────┬───┬────────┬────────┐
│ super │ inode  │ block  │ inodes │ … │ inodes │ data   │
│ block │ bitmap │ bitmap │ 0–15   │   │ 64–79  │ blocks │
└───────┴────────┴────────┴────────┴───┴────────┴────────┘
```

| Step | Inode bitmap | Block bitmap | Directory entries written |
|---|---|---|---|
| `/`: inode 0, a data block | 1000… | 1000 0000… | in `/`: `<.., -1>` |
| `/os`: inode 1, a data block | 1100… | 1100 0000… | in `/`: `<os, 1>`<br>in `/os`: `<.., 0>` |
| `yunming.txt`: inode 3, an indirect block, data blocks | 1101… | 1111 1111… | in `/os`: `<yunming.txt, 3>` |

- 60 KB = 15 blocks: 12 direct, 3 through the **indirect block**.

> [!NOTE]
>
> **Q. Consider a disk where blocks 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 17, 18, 25, 26, and 27 are free and the rest of the blocks are allocated. The free-space bit map would be?** *(Tutorial 8)*
>
> Bit $i$ for block $i$, here **1 = free**: the textbook's convention, the reverse of the lecture's bitmaps.
>
> `001111001111110001100000011100000…`
>
> - ➕
>   - the first free block is quick to find:
>
>     $$
>     \text{bits per word} \times \text{all-0 words} + \text{offset of the first 1 bit}
>     $$
>
> - ➖
>   - fast only while the whole map is in memory: a 1 TB disk with 4 KB blocks needs a 32 MB map

## 3. Berkeley Fast File System

- FFS's 6 changes to the BSD 4.1 file system:
  1. block size 1024 → **4096** bytes
  2. **inodes distributed** among the tracks, close to their data
  3. a **bitmap** instead of a free list
  4. files allocated **contiguously** where possible
  5. **10% of the disk reserved**
  6. **skip-sector positioning**, by the OS or the disk controller

<img src="assets/lec21-block-groups.png" alt="Three concentric block groups, each holding its own inodes, free space bitmap and data blocks for the files in some directories" style="zoom:30%;" />

Each block group holds inodes, a free-space bitmap, and the data of the files in a few directories.

> [!NOTE]
>
> **Q. Some file systems are good for small file manipulations while others are good for large file operations. How to design a file system that is good for both small and large file manipulations.** *(past final)*
>
> The Unix inode with FFS placement:
>
> 1. **direct pointers** for small files: one read per block, no index blocks
> 2. **single, double, triple indirect pointers**, paid only by large files: $\times 1024$ blocks per level
> 3. **block groups**: inodes close to their data, a directory and its files in the same group → few seeks
> 4. **first-free allocation**, 10% or more free: **big sequential runs** for large files

## 4. Other File Systems: FAT and NTFS

### 4.1 FAT

<img src="assets/lec21-fat.png" alt="FAT entries 31 and onward chain file 31's blocks 0, 1, 2 and 3 across the disk blocks with the same indices; dotted entries are free" style="zoom:35%;" />

File 31's chain: entry 31 → its block 0 → block 1 → block 2 → block 3, each at the same index on disk.

- `file_read(31, <2, x>)`, offset $x$ in file block 2:
  1. index the FAT with the file number, 31
  2. follow the list to block 2
  3. read that disk block into memory
- `file_write(31, <3, y>)`: grab a free block, link it at the end of the list.
- **Format**: zero the blocks and mark every FAT entry free, **quick format**: only mark the FAT entries free.
- FAT is simple enough for device firmware.

> [!NOTE]
>
> **Q. What are the advantages of the variant of linked allocation that uses a FAT to chain together the blocks of a file?** *(past final)*
>
> **Linked allocation**: each block holds a pointer to the file's next block.
>
> FAT moves those pointers into one table at the start of the volume:
>
> 1. **faster random access**: the FAT can be **cached** in memory
>    - block $i$ takes $i$ FAT entries in memory instead of $i$ disk reads
> 2. **whole blocks hold data**: no pointer inside a data block
> 3. **simple allocation**: free blocks are marked in the same table
> 4. **quick format**: only mark the FAT entries free

> [!NOTE]
>
> **Q. Compare Unix inode-based indexed allocation and FAT-style linked allocation. For each file system, explain (a) how file blocks are located, (b) one advantage, and (c) one disadvantage.** *(2026 spring midterm)*
>
> | | Unix inode: indexed | FAT: linked |
> |---|---|---|
> | (a) block $i$ located by | 12 **direct pointers**, then single, double, triple **indirect** blocks | file number = index of the first block, then $i$ entries through the FAT |
> | (b) advantage | fast **random access**: at most 3 index blocks, then the data | **simple**: first block in $O(1)$, good sequential access |
> | (c) disadvantage | **tiny files**: 1 byte takes an inode and a data block | **random access** $O(N)$<br>a file's blocks scatter → many seeks |

### 4.2 NTFS

```text
small file
┌───────────┬───────────┬─────────────────┬────────┐
│ Std. Info │ File Name │ Data (resident) │ (free) │
└───────────┴───────────┴─────────────────┴────────┘
medium file
┌───────────┬───────────┬────────────────────┬────────┐
│ Std. Info │ File Name │ Data (nonresident) │ (free) │
└───────────┴───────────┴──┬─────┬───────────┴────────┘
                           │     └──► extent 2: (start, length)
                           └──► extent 1: (start, length)
large file
┌───────────┬────────────┬───┬────────────────────┐
│ Std. Info │ Attr. List │ … │ Data (nonresident) │
└───────────┴─────┬──────┴───┴────────────────────┘
                  └──► more MFT records, each with
                       Data (nonresident) → extents
```

The data sits **resident** in the record, in extents, or behind more MFT records, by file size.

> [!NOTE]
>
> **Q. Which allocation method has the best performance in most cases? What information needs to be stored?**
>
> **What is an extent?** *(review list)*
>
> **Contiguous allocation**: each file occupies one run of contiguous blocks.
>
> - best performance in most cases: fast sequential and random access
> - stores only the **start block** and the **length**
> - ➖
>   - finding space, knowing the file size in advance, external fragmentation → compaction
>
> An **extent**: a contiguous run of disk blocks, a file being allocated as one or more.

## 5. Directories and Links

> [!NOTE]
>
> **Q. What are the two problems in organizing the directory?** *(review list)*
>
> A single directory for all files has 2 problems:
>
> 1. **naming**: two users can't give different files the same name, and one file can't have several names
> 2. **grouping**: no logical grouping of files by property
>
> | Structure | Naming | Grouping |
> |---|:-:|:-:|
> | single-level | ❌ | ❌ |
> | two-level: one directory per user | ✅ | ❌ |
> | tree | ✅ | ✅ |
> | acyclic graph: shared subdirectories and files | ✅, aliases | ✅ |

> [!NOTE]
>
> **Q. What is a link?** *(review list)*
>
> **Link**: another name (pointer) for a file, **resolving** it follows the pointer.
>
> | | **Hard link** | **Symbolic link** |
> |---|---|---|
> | Is | another directory entry for the same inode | a file whose data is a pathname |
> | Resolved | at lookup: the entry names the inode | at `open`, by following the path |
> | Target removed | the file lives on while its link count $> 0$ | the link **dangles** |
> | Target may not exist | ❌ | ✅ |
> | Across file systems | ❌: an inumber is local to its FS | ✅ |
> | To a directory | ❌: could form cycles | ✅ |

> [!NOTE]
>
> **Q. How to solve the dangling pointer problem in acyclic-graph directories?**
>
> 1. **backpointers**: the file records all names pointing to it, so all are deleted with it
> 2. **entry-hold count**: delete the file only when its count of names reaches 0 (the Unix link count)
>
> **How to guarantee no cycles in a general graph directories?** *(review list)*
>
> 1. links only to **files**, not subdirectories
> 2. **garbage collection** of unreachable files
> 3. a **cycle detection** algorithm on every new link

> [!NOTE]
>
> **Q. Assume that `/data/original` and `/data/other` are existing regular files. Consider these operations, executed in order:**
>
> ```c
> symlink("/data/original", "/link1");
> symlink("/link1", "/link2");
> symlink("/data/other", "/link1");
> ```
>
> **Assume the first two `symlink()` calls succeed.** *(HW4)*
>
> **1. What should the third `symlink()` call return? Explain why.**
>
> **`-1`**: `/link1` already exists, and `symlink` never replaces an existing pathname.
>
> - `/link1` still points to `/data/original`
>
> **2. After the third call, which file should `open("/link2", O_RDONLY)` access? Explain the pathname-resolution sequence.**
>
> **`/data/original`**:
>
> 1. `/link2` → a `T_SYMLINK` inode, its data `/link1` → follow
> 2. `/link1` → a `T_SYMLINK` inode, its data `/data/original` → follow
> 3. `/data/original` → a regular file → open it
>
> At most 10 links are followed: a cycle returns an error.
>
> **3. What happens when `/link2` is opened with `O_RDONLY | O_NOFOLLOW`? Explain how this differs from opening `/link2` without `O_NOFOLLOW`, including which inode is opened.**
>
> **Base your answers on the symbolic-link behavior specified in this assignment.**
>
> | Opening `/link2` | Inode opened |
> |---|---|
> | `O_RDONLY` | `/data/original`'s, after following 2 links |
> | `O_RDONLY \| O_NOFOLLOW` | `/link2`'s own `T_SYMLINK` inode: no link followed, `fstat` shows the symlink |
