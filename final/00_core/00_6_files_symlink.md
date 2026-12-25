# Core 6: File System, Symbolic Links

- **Project 4**: a ==**symbolic link**== is an inode of type `T_SYMLINK` whose **data is a path**.
- You write `sys_symlink` (store the path) and the loop of `sys_open` that follows links.
- **Type** in `core_6_files_symlink/`: `1_symlink.c` (check 6.1), `2_open.c` (check 6.2).

## 1. The Inode Calls

| Call | The inode after it |
|---|---|
| `begin_op()` … `end_op()` | every file-system change sits between them: **one `end_op` per `begin_op`, on every `return`** |
| `create(path, T_SYMLINK, 0, 0)` | new, **locked**<br>**0**: not made, for example the path exists |
| `namei(path)` | found, **not locked**<br>**0**: no such path |
| `ilock(ip)` | locked, its fields are loaded |
| `iunlockput(ip)` | unlocked **and** let go: for an inode you hold locked |
| `iput(ip)` | let go: for an inode you hold **unlocked** |
| `readi(ip, 0, (uint64)buf, off, n)` | reads **up to** `n` bytes into a kernel buffer<br>needs the lock<br>returns the bytes read |
| `writei(ip, 0, (uint64)buf, off, n)` | writes `n` bytes from a kernel buffer<br>needs the lock<br>returns the bytes written |
| `argstr(n, buf, MAXPATH)` | argument `n` as a string in `buf`<br>returns its **length**, or -1 |

## 2. `sys_symlink(target, path)`

**Spine**: arguments → `begin_op` → create the inode → write the target into it → let go → `end_op`.

```c
uint64 sys_symlink(void)
{
    char target[MAXPATH], path[MAXPATH];
    struct inode *ip;
    int n;

    // 1 arguments; n = the target's length
    n = argstr(0, target, MAXPATH);
    // bad input: a bad address, or too long
    if (n < 0)
        return -1;
    if (argstr(1, path, MAXPATH) < 0)
        return -1;

    // 2 begin
    begin_op();
    // 3 a new locked inode
    ip = create(path, T_SYMLINK, 0, 0);
    // nothing there: not made, e.g. path exists
    if (ip == 0) {
        // still held: the transaction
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

- The target **need not exist**: only `path` is looked at.
- `n` bytes are written: the data holds **no `'\0'`**.

## 3. `sys_open`: Follow the Links

**Spine**: find the inode, lock it → `while` it is a link and `O_NOFOLLOW` is not set: read its path, let it go, find that path, lock it → open the last inode.

```c
uint64 sys_open(void)
{
    char path[MAXPATH];
    struct inode *ip;
    int omode, n, links;

    argint(1, &omode);
    if (argstr(0, path, MAXPATH) < 0)
        return -1;

    // 1 find the inode, lock it
    begin_op();
    ip = namei(path);
    // nothing there: no such path
    if (ip == 0) {
        end_op();
        return -1;
    }
    ilock(ip);

    links = 0;
    // 2 while it is a link
    // with O_NOFOLLOW the link itself is opened
    while (ip->type == T_SYMLINK
           && (omode & O_NOFOLLOW) == 0) {
        // boundary: 10 links followed,
        // an 11th: a cycle or too long a chain
        if (links == 10) {
            // still held: inode, transaction
            iunlockput(ip);
            end_op();
            return -1;
        }
        links++;
        // read its path, 1 byte kept for '\0'
        n = readi(ip, 0, (uint64)path, 0,
                  MAXPATH - 1);
        // the data has no '\0'
        path[n] = 0;
        // let the link go
        iunlockput(ip);

        // find that path, lock it
        ip = namei(path);
        // nothing there: the target is missing
        if (ip == 0) {
            end_op();
            return -1;
        }
        ilock(ip);
    }
    // 3 the rest of sys_open, given
    return open_fd(ip);
}
```

- The loop body ends as step 1 ends: **`namei`, test 0, `ilock`**.
- Before each `return -1`, ask **what is held now**:
    - after `namei` failed: only the transaction
    - at `links == 10`: the locked inode too
- In the real `sys_open` the loop comes after the `if (omode & O_CREATE) … else …` block: there `ip` is locked on both ways.
- `open_fd(ip)` stands for the rest of `sys_open`, which is given.

## 4. Rule Changes

| The task says | Change | Tested in |
|---|---|---|
| the **target must exist** | in `sys_symlink` before `create`: `namei(target)`, 0 → `end_op`, -1<br>else `iput` | 11.2 |
| at most **N** links | `links == N` | |
| **read a link** (`readlink`) | `begin_op`, `namei`, 0 → `end_op`, -1<br>`ilock`, type is not `T_SYMLINK` → `iunlockput`, `end_op`, -1<br>`readi` into a kernel buffer, `iunlockput`, `end_op`<br>`copyout` the bytes read | |
| a **hard link** instead | no new inode: `ip->nlink++`, `iupdate`, `dirlink` in the parent directory | |
