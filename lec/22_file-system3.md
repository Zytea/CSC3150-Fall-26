# Lec 22: Buffer Cache and File System Reliability

## Exam Facts

- ==**Buffer cache**==: memory used to cache FS data, disk blocks and metadata.
  - disk blocks: block address → disk content
  - name translations: path → inode
  - it can hold **dirty** blocks: modified, not yet on disk
  - size: too much → few apps can run, too little → slow file access
    - **adjust the boundary dynamically** → balance the disk access rates of paging and file access

| | Demand paging | Buffer cache |
|---|---|---|
| Replacement | LRU infeasible → an approximation (clock) | **full LRU** affordable |
| Eviction | not-recently-used pages, when memory is nearly full | **+ dirty blocks written back periodically**, even if recently used → less data lost on a crash |

- **LRU** in the buffer cache:
  - ➕
    - works very well for name translation
    - works well while memory holds the working set of files
  - ➖
    - a **scan** through the FS flushes the cache with blocks used once → **use once**: discard a block as soon as it is used
- ==**Unified buffer cache**==: one page cache for `mmap` and for `read()`, `write()` → file data cached **once**.
  - without it: cached **twice**, in the buffer cache and the page cache (double caching)
- **Read-ahead** (prefetching): fetch the next blocks early, since most file access is **sequential**.
  - too much delays other apps' requests, too little causes many seeks
- ==**Delayed writes**==: the buffer cache is a **write back** cache, `write()` returns once the data is in it.
  - `read()` is served from the cache → it sees earlier writes, even before they reach disk
  - data reaches disk when:
    1. its block is evicted
    2. the cache is flushed periodically (Linux: every 30 s)
    3. the app calls `fsync`
  - ➕
    - latency: return to the user without writing to disk
    - the disk scheduler orders many writes: the elevator avoids random seeks
    - delayed allocation: a file's blocks allocated together → can be contiguous
    - some short-lived files never reach disk
  - ➖
    - a crash loses the dirty blocks
    - a lost directory block loses the pointer to a file's inode → leaked space, an **inconsistent FS**
- **Three "ilities"**:
  1. ==**availability**==: the probability that the system can accept and process requests
  2. ==**durability**==: the ability to recover data despite faults, the **minimum** an FS needs
  3. ==**reliability**==: performing the required functions under stated conditions for a specified time
- **Threats to reliability**:
  1. **interrupted operation**: one FS operation updates **several blocks**: bitmap, inode, directory entry
     - a crash between them leaves the FS **inconsistent**
     - fix: **transactions**, all updates happen or none
  2. **loss of stored data**: the storage medium fails
     - fix: **redundancy**, error-correcting codes on one device, replication across devices (RAID)

| Approach | Normal operation | After a crash |
|---|---|---|
| ==**Careful ordering**==<br>FAT, FFS + `fsck` | each step builds structure, the last one links it into the FS | scan the whole FS, finish or clean up: time **proportional to disk size** |
| ==**Copy-on-write**==<br>ZFS, NetApp WAFL | build a new version that reuses the unchanged blocks, the last step declares it ready | nothing to do: the old version is still valid |
| ==**Journaling**==<br>ext3, NTFS | log the updates, commit, then apply them to the FS | scan the journal only: redo or discard |

- ==**Transaction**==: an atomic sequence of reads and writes, from one consistent state to another.
  - a critical section's atomic update, extended from memory to **persistent storage**
  - structure:
    1. **begin**: get a transaction ID
    2. do the updates
    3. a failure, or a conflict with another transaction → **roll back**
    4. **commit**
  - ==**log**==: appending one record is atomic → a **commit** record seals a whole series of actions
- **Journaling FS**: the FS structures are never modified directly.
  1. write an operation's updates as one transaction in the ==**journal**== (intention list), in dedicated disk blocks
  2. write its **commit** record
  3. apply the changes to the FS structures, then free the journal entries
  - after a crash, scan the journal:
    - a transaction with its **commit** record → **redo** it
    - a transaction without a commit → **discard** it: the FS never saw it
  - ➕
    - updates are **atomic** even through crashes: fully applied or discarded
  - ➖
    - all data written **twice** → modern FSs journal **metadata only**, writing file contents directly
  - ==**log-structured FS**==: all data stays in log form, while a journal is used only for recovery

## 1. Buffer Cache

- The kernel must copy disk blocks into memory to read or modify them → keep them there: **temporal locality**.

<img src="assets/lec22-buffer-cache.png" alt="Memory holds the PCB's file descriptors and cached data blocks, inodes, directory data blocks and the free bitmap; a row of block frames, each with a state such as free, dir, dirty or inode dirty; a dirty block is written back to the disk's block groups" style="zoom:40%;" />

Cached data blocks, inodes, directory blocks and the free bitmap, each frame with a state.

- What each call does in the cache:
  1. **`open`**: per path component, load the directory's block and search it for the name → the inode
     - a new open file description and fd then reference it
  2. **`read`**: from the inode, traverse the index to the data block, load it, copy all or part to the user's buffer
  3. **`write`**: like `read`, but may allocate new blocks, changing the free bitmap
     - the blocks and the inode turn **dirty**, written back later
  4. **eviction**: a dirty block passes through a transient "being written" state before its frame is reused
- Full LRU is affordable: the kernel makes every buffer-cache access itself → it keeps the exact order.
  - the scan that breaks it: `find . -exec grep foo {} \;`
- The elevator algorithm interleaves the prefetches of concurrent apps.

> [!NOTE]
>
> **Q. What’s the difference between the I/O using or not using unified buffer cache?** *(review list)*
>
> | | Without | With a unified buffer cache |
> |---|---|---|
> | memory-mapped I/O (`mmap`) | buffer cache, copied into the page cache | the page cache |
> | `read()`, `write()` | buffer cache: disk blocks | the same page cache |
> | file data cached | **twice**: double caching | **once** |
>
> Without it, one file's data sits in both caches, which must be kept consistent.

## 2. Reliability

- A crash or power loss mid-operation:
  - some operations in progress complete, some are lost
  - an overwrite of a block may complete only partly
- Durability is not enough: even **without a buffer cache**, the disk completes a file operation's updates **one at a time**.
  - with sector remapping, one block update can need several sector updates

### 2.1 Careful Ordering and Copy-on-Write

- Careful ordering: data block ⇐ inode ⇐ free bitmap ⇐ directory.
- Copy-on-write seems expensive, but updates batch and many disk writes run in parallel.

FFS creating a file:

| Normal operation, in order | Recovery (`fsck`) |
|---|---|
| 1. allocate a data block<br>2. write the data block<br>3. allocate an inode<br>4. write the inode block<br>5. update the free-block and free-inode bitmaps<br>6. add the name → inumber to the directory<br>7. update the directory's modify time | scan the inode table: an unlinked file is deleted or put in `lost+found`<br>compare the free-block bitmap with the inode trees<br>scan directories for missing update and access times |

### 2.2 Transactions

Transfer \$100 from Alice's account to Bob's:

```sql
BEGIN;  -- BEGIN TRANSACTION
UPDATE accounts SET balance = balance - 100.00
    WHERE name = 'Alice';
UPDATE branches SET balance = balance - 100.00
    WHERE name =
        (SELECT branch_name FROM accounts
            WHERE name = 'Alice');
UPDATE accounts SET balance = balance + 100.00
    WHERE name = 'Bob';
UPDATE branches SET balance = balance + 100.00
    WHERE name =
        (SELECT branch_name FROM accounts
            WHERE name = 'Bob');
COMMIT; -- COMMIT WORK
```

The same idea in a log:

```text
Start Trans N
    Get $10 from account A
    Get $7 from account B
    Get $13 from account C
    Put $15 into account X
    Put $15 into account Y
Commit Trans N    ◄── one atomic append seals all 5
```

### 2.3 Journaling

- A transaction is **committed once fully written to the journal**, forced to disk, sped up by NVRAM.
- Linux ext2 + a journal = **ext3**.

> A4 (xv6):
>
> - each FS operation that may write the disk sits between `begin_op()` and `end_op()`, a large `write` in several pairs
> - the operations in progress share one log transaction
> - changed buffers are logged by `log_write(bp)`, not `bwrite`

Creating a file:

| Without journaling | With journaling |
|---|---|
| find free data blocks, a free inode, a slot for the directory entry | the same |
| write the bitmap: mark them used | [log] write the bitmap change |
| write the inode to point to the blocks | [log] write the inode |
| write the directory entry to point to the inode | [log] write the directory entry<br>[log] **commit** |

<img src="assets/lec22-journal.png" alt="The log in non-volatile storage: done entries, pending entries, then start, three logged writes for the free space map, inode table and directory entries, and commit, between tail and head; arrows show each logged write's target on disk" style="zoom:40%;" />

The log runs from tail to head: done, pending, then the new transaction from start to commit.

- After the commit, every FS access looks in the journal first: the on-disk structures may be stale.

> [!NOTE]
>
> **Q. A journaling file system writes metadata updates to a journal before applying them to the main file system.**
>
> **Answer the following:**
>
> **(a) What problem is journaling trying to solve?**
>
> One FS operation updates **several blocks**: bitmap, inode, directory entry.
>
> - a crash between them leaves the FS **inconsistent**, e.g. a block marked used that no inode points to
> - journaling makes the updates **atomic**: fully applied or discarded
>
> **(b) After a crash, what does recovery do with the journal?** *(2026 spring midterm)*
>
> Scan the journal:
>
> 1. a transaction with its **commit** record → **redo** it
> 2. a transaction without a commit → **discard** it: the FS never saw it
>
> → consistent again, without scanning the whole FS.
