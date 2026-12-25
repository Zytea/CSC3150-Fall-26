# Core 5: File System, Block Map

- **Project 4**: a file's blocks hang off the inode's `addrs[]`, **directly** or through **index blocks**.
- `bmap(ip, bn)` returns the disk block number of the file's block `bn`. A missing block is allocated.
- **Type** in `core_5_files_bmap/`: `1_bmap.c` (check 5.1).

## 1. The Address Tree

```text
ip->addrs[]
[0..9] ───────────────────────> data  direct
[10]   ─> [index] ────────────> data  single
[11]   ─> [root] ─> [child] ──> data  double
[12]   ─> [root] ─> [child] ──> data  double

file blocks bn
[0..9]  0 to 9
[10]    10 to 265
[11]    266 to 65,801
[12]    65,802 to 131,337
```

- ==**Index block**==: one disk block that holds **256 block numbers**. An entry that holds 0 = no block yet.

| Name | Gives |
|---|---|
| `NDIRECT` | 10: the direct slots `addrs[0..9]` |
| `NINDIRECT` | 256: the entries of one index block |
| `DNINDIRECT` | 256 × 256: the data blocks under one double slot |
| `bread(ip->dev, addr)` | the block as `struct buf *bp`<br>its bytes are `bp->data` |
| `(uint *)bp->data` | an index block read as an array of 256 block numbers |
| `brelse(bp)` | lets the buffer go: **once for every `bread`** |
| `log_write(bp)` | records a **changed** block for the disk<br>call it **before** `brelse` |
| `balloc(ip->dev)` | the number of a new zeroed block, or **0**: disk full |

## 2. `follow`: One Walk for Every Depth

- It starts at `ip->addrs[slot]`, then takes entry `index[0]`, `index[1]`, … through `depth` index blocks.
- `depth` 0 = direct, 1 = single, 2 = double.

**Spine**: the slot in the inode → per index block: read it, take the entry → the block number. A 0 on the way: allocate, store.

**1 The slot in the inode**

```c
static uint follow(struct inode *ip, uint slot,
                   uint *index, int depth)
{
    uint addr, *a;
    struct buf *bp;

    addr = ip->addrs[slot];
    // nothing there: no block yet
    if (addr == 0) {
        addr = balloc(ip->dev);
        // nothing there: disk full
        if (addr == 0)
            return 0;
        ip->addrs[slot] = addr;
    }
```

**2 Each index block on the way**

```c
    for (int level = 0; level < depth; level++) {
        bp = bread(ip->dev, addr);
        a = (uint *)bp->data;
        addr = a[index[level]];
        // nothing there: no block yet
        if (addr == 0) {
            addr = balloc(ip->dev);
            if (addr == 0) {
                // still held: the buffer
                brelse(bp);
                return 0;
            }
            a[index[level]] = addr;
            // order: the index block changed,
            // log it before brelse
            log_write(bp);
        }
        // still held: the buffer
        brelse(bp);
    }
    return addr;
}
```

- Step 1 and the loop body share **the same 4 steps**: read a number, 0 → `balloc`, 0 again → fail, store it.
    - the loop adds the buffer: `log_write` after the store, `brelse` on every way out
- A new **slot** needs no `log_write`: the inode goes to the disk by `iupdate`, which the caller does.

## 3. `bmap`: Which Slot, Which Entries

**Spine**: direct? → single? → double? Before each next case, subtract the blocks of the case above.

```c
static uint bmap(struct inode *ip, uint bn)
{
    uint slot;
    uint index[2];

    // direct: the slot is bn itself
    if (bn < NDIRECT)
        return follow(ip, bn, index, 0);
    bn -= NDIRECT;

    // single: slot 10, entry bn
    if (bn < NINDIRECT) {
        index[0] = bn;
        return follow(ip, NDIRECT, index, 1);
    }
    bn -= NINDIRECT;

    // double: slot 11 or 12
    if (bn < 2 * DNINDIRECT) {
        slot = NDIRECT + 1 + bn / DNINDIRECT;
        bn %= DNINDIRECT;
        // entry in the root, entry in the child
        index[0] = bn / NINDIRECT;
        index[1] = bn % NINDIRECT;
        return follow(ip, slot, index, 2);
    }
    // bad input: past the largest file
    panic("bmap: out of range");
}
```

| `bn` = 70,000 | Value |
|---|---|
| `bn -= NDIRECT` | 69,990 |
| `bn -= NINDIRECT` | 69,734 |
| `slot = 11 + 69,734 / 65,536` | **12** |
| `bn %= DNINDIRECT` | 4,198 |
| `index[0] = 4,198 / 256` | **16** |
| `index[1] = 4,198 % 256` | **102** |

## 4. Rule Changes

| The task says | Change | Tested in |
|---|---|---|
| **free** every block of the file | per slot: free the blocks under it first, then the block<br>depth by recursion | 11.1 |
| a **triple** slot | one more case: `index[3]`, depth 3, `bn / DNINDIRECT`, then the double split | |
| **other counts**: 11 direct, 1 single, 1 double | only `NDIRECT` and the test `bn < DNINDIRECT` | |
| **count** the blocks a file uses | the same walk, read only: count every number that is not 0 | |
