// a pretend xv6 behind proc.h: proc[], wait_lock, sleep, user memory, printk
#include <stdarg.h>
#include "fail.h"
#include "proc.h"

static const char *now = "";
struct proc proc[NPROC];
struct spinlock wait_lock;
static struct proc *cur;            // myproc()
static long long args[4];
static int held;                    // spinlocks held now
static struct spinlock *lastlock;   // the last spinlock acquired
static int frees;                   // freeproc calls
static int fetched;                 // myproc, argint, argaddr calls: 0 = not started
static void *slept_on;              // chan of the last sleep_prepare
static int sleeps;
static void (*sleep_hook)(void);    // runs in sleep(): another process's turn
#define UBASE 0x1000ULL
static char umem[4096];             // user memory: addresses UBASE .. UBASE + 4096
static char out[4096];              // what printk printed
static int outlen;

struct proc *myproc(void)
{
    fetched++;
    return cur;
}

void argint(int n, int *ip)
{
    *ip = (int)args[n];
    fetched++;
}

void argaddr(int n, uint64 *ip)
{
    *ip = (uint64)args[n];
    fetched++;
}

void acquire(struct spinlock *lk)
{
    want(!lk->locked, "%s: acquire of a spinlock this CPU holds: panic: acquire", now);
    lk->locked = 1;
    held++;
    lastlock = lk;
}

void release(struct spinlock *lk)
{
    want(lk->locked, "%s: release of a spinlock that is not held: panic: release", now);
    lk->locked = 0;
    held--;
}

void freeproc(struct proc *p)
{
    want(p->lock.locked, "%s: freeproc needs the child's p->lock held", now);
    want(p->parent == 0, "%s: clear p->parent before freeproc (kwait does)", now);
    p->state = UNUSED;
    p->pid = 0;
    p->killed = 0;
    p->xstate = 0;
    frees++;
}

int killed(struct proc *p)
{
    return p->killed;
}

void sleep_prepare(void *chan)
{
    want(wait_lock.locked, "%s: sleep_prepare without wait_lock: a lost wakeup", now);
    slept_on = chan;
}

void sleep(void)
{
    want(held == 0, "%s: sleep() with a spinlock held", now);
    want(slept_on == cur, "%s: sleep without sleep_prepare(p) first", now);
    sleeps++;
    want(sleeps < 5, "%s: sleeps again and again: never returns", now);
    want(sleep_hook != 0, "%s: sleeps, but nothing will wake it: hangs", now);
    sleep_hook();
    slept_on = 0;
}

static int uok(uint64 va, uint64 len)
{
    return va >= UBASE && va + len <= UBASE + sizeof(umem);
}

int copyin(pagetable_t pt, uint64 psz, char *dst, uint64 srcva, uint64 len)
{
    want(pt == cur->pagetable && psz == cur->sz, "%s: copyin needs p->pagetable, p->sz", now);
    if (!uok(srcva, len))
        return -1;
    memcpy(dst, umem + (srcva - UBASE), len);
    return 0;
}

int copyout(pagetable_t pt, uint64 psz, uint64 dstva, char *src, uint64 len)
{
    want(pt == cur->pagetable && psz == cur->sz, "%s: copyout needs p->pagetable, p->sz", now);
    if (!uok(dstva, len))
        return -1;
    memcpy(umem + (dstva - UBASE), src, len);
    return 0;
}

int printk(char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(out + outlen, sizeof(out) - outlen, fmt, ap);
    va_end(ap);
    outlen += n;
    return n;
}

static pagetable_t fakept = (pagetable_t)0x80001000;

// a fresh table: slot 0 = init (pid 1), slot 1 = the caller (pid 2, child of init)
static void fresh(const char *what)
{
    now = what;
    memset(proc, 0, sizeof(proc));
    memset(&wait_lock, 0, sizeof(wait_lock));
    memset(umem, 0, sizeof(umem));
    memset(out, 0, sizeof(out));
    outlen = 0;
    held = 0;
    frees = 0;
    sleeps = 0;
    slept_on = 0;
    sleep_hook = 0;
    proc[0].state = SLEEPING;
    proc[0].pid = 1;
    proc[1].state = RUNNING;
    proc[1].pid = 2;
    proc[1].parent = &proc[0];
    proc[1].pagetable = fakept;
    proc[1].sz = 0x4000;
    cur = &proc[1];
}

// a new process in slot i with this pid, parent and state
static struct proc *mk(int i, int pid, struct proc *parent, enum procstate st)
{
    proc[i].pid = pid;
    proc[i].parent = parent;
    proc[i].state = st;
    return &proc[i];
}

static void nolocks(void)
{
    want(held == 0, "%s: returns with a spinlock still held", now);
}
