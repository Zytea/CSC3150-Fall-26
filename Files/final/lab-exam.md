# Final Lab Exam: 2.5-Day Plan

## 1. Plan

The exam, from the course email:

- on a computer, mainly **coding questions**
- tested: all homeworks and all lectures, except Modern Computer Systems (Lec 10, 14, 19)

`final/practice/` has 25 questions, built like the homeworks: struct, rules and hints are given, you add the lines.

| Half-day | Do | Time |
|---|---|---|
| 1 | **Fill** 1–9 | 2.5 h |
| 2 | **Write** 1–9 | 3.5 h |
| 3 | **Fill** 10–18 | 2.5 h |
| 4 | **Write** 10–18 | 3.5 h |
| 5 | **Mock exam**, then redo the ❌ ones | 3 h |

- **Fill** (`round1/`): the code is there, with blanks. About 15 minutes each.
- **Write** (`round2/`): only the hints are left. 20 to 25 minutes each.
- **Mock exam**: write 2, 3, 7, 11, 14 and 18 again in 2 hours, no answers.
- Short of time: stop at any number.
  - 1–12: the homeworks, as the email recommends.
  - 13–18: code from the lectures.
  - 19–25: extra.
- In the breaks: Exam Facts of Lec 15–18 and 20–24, for the questions that are not code.
  - The earlier lectures were in the midterm.

## 2. One Question

1. Read the comment on top and the struct.
2. Read the answer once (`answers/`), 5 minutes at most. Close it.
3. Fill or write. Copilot and autocomplete off.
4. Check. Every ❌ line comes with its reason.
5. Stuck for 3 minutes: open the answer, close it, type the line from memory.

```powershell
# question 3: fill, then write
python final/practice/check.py 3
python final/practice/check.py 3 2

# how far you are
python final/practice/check.py

# empty these again, for the mock exam
python final/practice/check.py new 2 3 7 11 14 18
```

| # | Question | From | Lines | Pattern |
|---|---|---|---|---|
| [1](practice/round1/01_tick.c) | MLFQ: one tick, wake, boost | HW2 | 16 | — |
| [2](practice/round1/02_pick.c) | MLFQ: pick the next task | HW2 | 11 | Pick |
| [3](practice/round1/03_buffer.c) | Buffer: put, take, count | HW1 | 19 | Buffer |
| [4](practice/round1/04_init.c) | Buffer: init, destroy | HW1 | 29 | — |
| [5](practice/round1/05_rwlock.c) | Reader-priority lock | HW1 | 29 | Lock |
| [6](practice/round1/06_mprotect.c) | `mprotect` | HW3 | 30 | Pages |
| [7](practice/round1/07_stack.c) | Stack growth: `vmfault` | HW3 | 16 | New page |
| [8](practice/round1/08_fork.c) | Fork: `uvmcopy` | HW3 | 13 | Pages, New page |
| [9](practice/round1/09_limits.c) | Six short ones: heap limit, `fetchaddr`, guard page | HW3 | 22 | — |
| [10](practice/round1/10_exec.c) | Exec: build the first stack | HW3 | 18 | — |
| [11](practice/round1/11_symlink.c) | `symlink` | HW4 | 19 | Disk operation |
| [12](practice/round1/12_bmap.c) | Large files: `bmap` | HW4 | 31 | Index block |
| [13](practice/round1/13_shell.c) | The shell runs `ls -l`, then `ls -l > out.txt` | Lec 4, 5 | 16 | Child process |
| [14](practice/round1/14_pipe.c) | A pipe: `ls -l \| wc -l` | Lec 6 | 19 | Child process |
| [15](practice/round1/15_turns.c) | Three threads take turns | Lec 3, 7, 8 | 10 | — |
| [16](practice/round1/16_condvar.c) | Buffer with a monitor | Lec 9 | 17 | Lock |
| [17](practice/round1/17_best.c) | SRTF, EEVDF, best fit, LRU, SSTF | Lec 11, 12, 15, 18, 20 | 18 | Pick |
| [18](practice/round1/18_clock.c) | Page replacement: Clock | Lec 18 | 18 | — |
| [19](practice/round1/19_itrunc.c) | Large files: `itrunc` | HW4 | 19 | Index block |
| [20](practice/round1/20_open.c) | `open` follows links | HW4 | 19 | Disk operation |
| [21](practice/round1/21_monitor.c) | Writer-priority lock with batches | HW1 | 36 | Lock |
| [22](practice/round1/22_server.c) | Copy a file, serve clients | Lec 5, 6 | 18 | Child process |
| [23](practice/round1/23_locks.c) | Spin lock, atomic add, semaphore | Lec 8, 9 | 15 | Lock |
| [24](practice/round1/24_banker.c) | Banker's: is the state safe? | Lec 13 | 12 | — |
| [25](practice/round1/25_walk.c) | Page table: `walk` | Lec 16, HW3 | 19 | — |

## 3. Eight Patterns

Learn these by heart. 17 of the 25 questions are built from them, plus their own conditions.

**Pick**

```c
int best = -1;
for (int i = 0; i < n; i++) {
    // the rule: who can be chosen?
    if (!entry[i].runnable)
        continue;
    // the rule: who is better?
    if (best == -1 || entry[i].level < entry[best].level)
        best = i;
}
return best;                       // -1: nobody
```

**Buffer**

```c
sem_wait(&q->empty);               // before the lock
pthread_mutex_lock(&q->m);
q->buf[q->tail] = tray;
q->tail = (q->tail + 1) % q->cap;  // around the circle
q->count++;
pthread_mutex_unlock(&q->m);
sem_post(&q->full);                // one more tray
```

**Lock**

```c
// get it
pthread_mutex_lock(&rw->m);
rw->readers_waiting++;
while (rw->writer_active)          // the rule: who must wait?
    pthread_cond_wait(&rw->ok_to_read, &rw->m);
rw->readers_waiting--;
rw->readers++;
pthread_mutex_unlock(&rw->m);

// give it back
pthread_mutex_lock(&rw->m);
rw->readers--;
// the rule: who can go now?
if (rw->readers == 0 && rw->writers_waiting > 0)
    sem_post(&rw->wlock);
pthread_mutex_unlock(&rw->m);
```

**Pages**

```c
// look at every page. Not mapped: return -1 (fork: continue)
for (va = start; va < end; va += PGSIZE) {
    pte = walk(pagetable, va, 0);
    if (pte == 0 || (*pte & PTE_V) == 0)
        return -1;
}

// change its bits
// (mprotect: in a second loop, after all the checks)
*pte = *pte & ~(PTE_R | PTE_W | PTE_X);  // clear
*pte = *pte | perm;                      // set
sfence_vma();                            // after the last one
```

**New page**

```c
mem = kalloc();
if (mem == 0)
    return 0;
memset(mem, 0, PGSIZE);      // fork: memmove the parent's page
if (mappages(pagetable, va, PGSIZE, (uint64)mem,
             PTE_R | PTE_W | PTE_U) != 0) {
    kfree(mem);              // undo
    return 0;
}
```

**Index block**

```c
bp = bread(ip->dev, addr);
a = (uint *)bp->data;
if ((addr = a[i]) == 0) {    // take entry i. 0: not there yet
    addr = balloc(ip->dev);
    if (addr) {
        a[i] = addr;
        log_write(bp);       // the block was changed
    }
}
brelse(bp);
```

**Disk operation**

```c
begin_op();
ip = create(path, T_SYMLINK, 0, 0);
if (ip == 0) {
    end_op();                // no inode yet
    return -1;
}
if (writei(ip, 0, (uint64)target, 0, n) != n) {
    iunlockput(ip);          // from here on, before end_op
    end_op();
    return -1;
}
iunlockput(ip);
end_op();
return 0;
```

**Child process**

```c
pid_t pid = fork();
if (pid == 0) {                    // the child
    dup2(fd, STDOUT_FILENO);       // it prints into fd
    close(fd);
    execvp(args[0], args);         // returns only on failure
    exit(1);
}
wait(&status);                     // the parent
return WEXITSTATUS(status);
```

## 4. In the Exam

- Read all questions first, start with the one you know best.
- One rule in the text → one `if` in the code.
- The given code is your cheat paper:
  - `bb_put` shows `bb_take`.
  - The singly-indirect case shows the doubly-indirect one.
- Leave no hint empty. These lines can always be written: lock, unlock, `return -1;`, `end_op();`.
- Last 10 minutes, check:
  - pairs: lock and unlock, `bread` and `brelse`, `begin_op` and `end_op`, `open` and `close`
  - a failure undoes what came before: `kfree`, `iunlockput`, `free`
  - a child process ends with `exit`
  - `&` in front of a mutex, semaphore or condition variable
  - `==` in an `if`, not `=`
  - brackets: `(*pte & PTE_V) == 0`
