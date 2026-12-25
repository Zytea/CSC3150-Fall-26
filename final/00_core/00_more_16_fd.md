# More 16: File System, Bitmap and Descriptors

- **xv6 functions outside the projects**: the free-block bitmap **under** `bmap`, and the descriptor table **above** the inode.
- **Files** in `more_16_fd/`: `1_balloc.c` (check 16.1), `2_fd.c` (check 16.2), `3_lseek.c` (check 16.3).

## 1. The Bitmap

- ==**Bitmap**==: bit `b` is 1 if **block `b` is in use**.
- The bits fill whole disk blocks: one bitmap block holds `BPB` = 8 × 1024 bits.

| Name | Gives |
|---|---|
| `sb.size` | the number of blocks on the disk |
| `BBLOCK(b, sb)` | the bitmap block that holds bit `b` |
| `bp->data[byte]` | one byte of that block: 8 bits |
| `log_write(bp)` | records a **changed** block<br>call it **before** `brelse` |
| `bzero(dev, b)` | fills block `b` with zeros |

- Bit `bi` of a bitmap block sits in **byte `bi / 8`**, under **mask `1 << (bi % 8)`**.
- The 3 bit operations are Core 3's: test `(x & mask) != 0`, set `x |= mask`, clear `x &= ~mask`.

## 2. `balloc` and `bfree`

**Spine of `balloc`**: every bitmap block → every bit of it, up to the disk's end → in use: next bit → free: set it, log, let go → zero the block → its number.

```c
static uint balloc(uint dev)
{
    struct buf *bp;
    uint byte;
    int mask;

    // 1 every bitmap block; b = its first bit
    for (uint b = 0; b < sb.size; b += BPB) {
        bp = bread(dev, BBLOCK(b, sb));
        // 2 every bit of it
        // boundary: stop at the disk's end,
        // the bits after it stand for no block
        for (uint bi = 0;
             bi < BPB && b + bi < sb.size; bi++) {
            byte = bi / 8;
            mask = 1 << (bi % 8);
            // 3 in use: next bit
            if ((bp->data[byte] & mask) != 0)
                continue;

            // 4 free: mark it in use
            bp->data[byte] |= mask;
            // order: log the change, then let go
            log_write(bp);
            brelse(bp);
            // a new block starts as zeros
            bzero(dev, b + bi);
            // 5 the block number
            return b + bi;
        }
        // still held: this bitmap block,
        // no free block in it
        brelse(bp);
    }

    // nothing there: the disk is full
    printf("balloc: out of blocks\n");
    return 0;
}
```

- The block number is **`b + bi`**: the bitmap block's first bit plus the bit inside it.
- 2 ways out of the inner loop, **each with its own `brelse`**: the `return`, and the end of the block.

```c
static void bfree(int dev, uint b)
{
    struct buf *bp;
    uint bi, byte;
    int mask;

    // 1 the bitmap block of b
    bp = bread(dev, BBLOCK(b, sb));
    // 2 its bit inside that block
    bi = b % BPB;
    byte = bi / 8;
    mask = 1 << (bi % 8);
    // bad input: the block is free already
    if ((bp->data[byte] & mask) == 0)
        panic("freeing free block");

    // 3 clear the bit
    bp->data[byte] &= ~mask;
    log_write(bp);
    brelse(bp);
}
```

- `bfree` needs **no loop**: `b` names its bit, `b % BPB`.

## 3. The Descriptor Table

```text
p->ofile[]       struct file        inode
[3] ──┬────────> type  FD_INODE
[4] ──┘ dup(3)   ref   2
[5] 0: free      off   100
                 ip ──────────────> size 300
```

- ==**File descriptor**==: an **index** into `p->ofile[NOFILE]`. A slot holds a pointer to a `struct file`, or 0.
- The **offset** lives in `struct file`: descriptors 3 and 4 share it.
- `f->ref` counts the **references** to the `struct file`: one per descriptor, in any process, that points to it.

**`argfd`**: argument `n` is a descriptor. It gives the number, the `struct file`, or both.

```c
int argfd(int n, int *pfd, struct file **pf)
{
    int fd;
    struct file *f;

    // 1 argument n as a number
    argint(n, &fd);
    // bad input: outside the table
    if (fd < 0 || fd >= NOFILE)
        return -1;
    // 2 its slot
    f = myproc()->ofile[fd];
    // nothing there: not open
    if (f == 0)
        return -1;

    // 3 results through pointers:
    // 0 = the caller does not want this one
    if (pfd != 0)
        *pfd = fd;
    if (pf != 0)
        *pf = f;
    return 0;
}
```

**`fdalloc`**: puts `f` into the lowest free slot.

```c
int fdalloc(struct file *f)
{
    struct proc *p = myproc();

    // from 0 up: the lowest free slot
    for (int fd = 0; fd < NOFILE; fd++) {
        if (p->ofile[fd] == 0) {
            p->ofile[fd] = f;
            return fd;
        }
    }
    // nothing there: every slot is taken
    return -1;
}
```

**`sys_dup`**: a second descriptor for the same `struct file`.

```c
uint64 sys_dup(void)
{
    struct file *f;
    int fd;

    // 1 the file of system call argument 0
    // second 0: the number is not wanted
    if (argfd(0, 0, &f) < 0)
        return -1;

    // 2 a second slot for it
    fd = fdalloc(f);
    // nothing there: no free slot
    if (fd < 0)
        return -1;
    // 3 half done: count the new descriptor
    // only when the slot is sure
    filedup(f);
    return fd;
}
```

- `struct file **pf`: the caller passes **`&f`**, the address of its own pointer.
- `fd >= NOFILE`, with `>=`: the slots are `0` to `NOFILE - 1`.

## 4. `sys_lseek(fd, offset, whence)`

| `whence` | The new offset |
|---|---|
| `SEEK_SET` | `offset` |
| `SEEK_CUR` | the offset now + `offset` |
| `SEEK_END` | the file size + `offset` |

**Spine**: arguments → type `FD_INODE`? → lock the inode → the base for `whence` → base + offset, not negative → store it → unlock → return it.

```c
uint64 sys_lseek(void)
{
    struct file *f;
    int offset, whence;
    int base, off;

    // 1 arguments
    if (argfd(0, 0, &f) < 0)
        return -1;
    argint(1, &offset);
    argint(2, &whence);
    // bad input: a pipe or a device
    // has no offset
    if (f->type != FD_INODE)
        return -1;

    // 2 lock: it guards the size
    // and the offset
    ilock(f->ip);
    // 3 the base
    if (whence == SEEK_SET)
        base = 0;
    else if (whence == SEEK_CUR)
        base = f->off;
    else if (whence == SEEK_END)
        base = f->ip->size;
    else {
        // bad input: no such whence
        // still held: the inode's lock
        iunlock(f->ip);
        return -1;
    }

    // 4 the new offset, in an int:
    // a negative sum must show
    off = base + offset;
    // bad input: before the start of the file
    if (off < 0) {
        // still held: the inode's lock
        iunlock(f->ip);
        return -1;
    }
    // 5 store, unlock, return
    f->off = off;
    iunlock(f->ip);
    return off;
}
```

- **3 ways out after `ilock`, 3 `iunlock`s.**
- `iunlock`, not `iunlockput`: the open file **keeps** its inode.
- `f->off` is a `uint`: the test `< 0` must be made on the `int`, before the store.
