# More 11: File System, Free the Blocks, Check the Target

- **Project 4 with another rule**: the address tree of Core 5 walked to **free** it, and `sys_symlink` of Core 6 with one more check.
- `// changed:` marks the lines added to Core 6's `sys_symlink`.
- **Files** in `more_11_files/`: `1_itrunc.c` (check 11.1), `2_symlink_existing.c` (check 11.2).

## 1. `itrunc`: Free Every Block of a File

```text
ip->addrs[]
[0..9] ───────────────────────> data  depth 0
[10]   ─> [index] ────────────> data  depth 1
[11]   ─> [root] ─> [child] ──> data  depth 2
[12]   ─> [root] ─> [child] ──> data  depth 2
```

- ==**depth**==: the index blocks between the slot and the data.
- `bmap` walks **one path** of this tree. `itrunc` walks **all of it**.

| Name | Gives |
|---|---|
| `bread(dev, b)` | block `b` as `struct buf *bp`<br>its bytes are `bp->data` |
| `brelse(bp)` | lets the buffer go: **once for every `bread`** |
| `bfree(dev, b)` | marks block `b` free |
| `iupdate(ip)` | writes the inode to the disk |

**`freetree`: one block and everything under it**

**Spine**: an index block? → free each entry's tree first → then the block itself.

```c
// Free block b and every block under it.
// depth: index blocks from b down to the data,
// 0 = b is a data block.
static void freetree(uint dev, uint b, int depth)
{
    struct buf *bp;
    uint *a;

    // 1 an index block: its entries first
    if (depth > 0) {
        bp = bread(dev, b);
        a = (uint *)bp->data;
        for (int j = 0; j < NINDIRECT; j++) {
            // nothing there: a[j] is 0, no block
            // else its tree, one level down
            if (a[j] != 0)
                freetree(dev, a[j], depth - 1);
        }
        // still held: the buffer
        brelse(bp);
    }
    // 2 order: b itself last,
    // after the blocks under it
    bfree(dev, b);
}
```

**`itrunc`: every slot of the inode**

**Spine**: every slot → skip an empty one → its depth → free its tree → slot = 0 → size 0, write the inode.

```c
void itrunc(struct inode *ip)
{
    int depth;

    // 1 every slot: 10 direct, 1 single, 2 double
    for (int i = 0; i < NDIRECT + 3; i++) {
        // nothing there: the slot holds 0
        if (ip->addrs[i] == 0)
            continue;
        // 2 how deep this slot is
        if (i < NDIRECT)
            depth = 0;
        else if (i == NDIRECT)
            depth = 1;
        else
            depth = 2;
        // 3 free everything under it
        freetree(ip->dev, ip->addrs[i], depth);
        // half done: a freed block must not
        // stay in the inode
        ip->addrs[i] = 0;
    }
    // 4 the file is empty now
    ip->size = 0;
    iupdate(ip);
}
```

- **One function for every depth**: a data block is the tree of depth 0.
- **The value 0 is tested twice**: in a slot of the inode, in an entry of an index block.
- 0 means no block: `bfree(dev, 0)` would free the boot block.
- No `log_write` here: an index block is only **read** before it is freed.

## 2. `sys_symlink`: The Target Must Exist

**Spine**: arguments → `begin_op` → **find the target, let it go** → create the inode → write the target into it → let go → `end_op`.

```c
uint64 sys_symlink(void)
{
    char target[MAXPATH], path[MAXPATH];
    struct inode *ip;
    int n;

    // 1 arguments; n = the target's length
    n = argstr(0, target, MAXPATH);
    if (n < 0)
        return -1;
    if (argstr(1, path, MAXPATH) < 0)
        return -1;

    // 2 begin
    begin_op();
    // changed: the 6 lines down to iput
    // look the target up once
    ip = namei(target);
    // nothing there: no such target
    if (ip == 0) {
        // still held: the transaction
        end_op();
        return -1;
    }
    // still held: namei's inode
    // it is not locked, so iput
    iput(ip);

    // 3 a new locked inode
    ip = create(path, T_SYMLINK, 0, 0);
    // nothing there: not made, e.g. path exists
    if (ip == 0) {
        end_op();
        return -1;
    }
    // 4 the target is the link's data
    writei(ip, 0, (uint64)target, 0, n);
    // 5 let go, end
    iunlockput(ip);
    end_op();
    return 0;
}
```

- **`iput`, not `iunlockput`**: `namei` returns its inode unlocked.
- `namei` and `iput` sit **inside** `begin_op` … `end_op`: `iput` may write to the disk.
- The target is only looked up, **not followed**: a target that is itself a link counts as existing.
