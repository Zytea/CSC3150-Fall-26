// the parts of xv6 that the system-call tasks use: kernel/proc.h, defs.h, param.h
#ifndef XV6_PROC_H
#define XV6_PROC_H

typedef unsigned int uint;
typedef unsigned long long uint64;
typedef uint64 *pagetable_t;

#define NPROC 64                // slots in proc[]

struct spinlock {
    int locked;
};

enum procstate { UNUSED, USED, SLEEPING, RUNNABLE, RUNNING, ZOMBIE };

struct proc {
    struct spinlock lock;
    enum procstate state;       // read under p->lock
    int killed;
    int xstate;
    int pid;
    struct proc *parent;        // 0 for init; guarded by wait_lock
    uint64 sz;                  // size of process memory (bytes)
    pagetable_t pagetable;
    char name[16];
    uint64 heapbase;            // heapsize: you add this
    struct proc *child;         // family: you add these
    struct proc *prev;
    struct proc *next;
    int times_scheduled;        // getprocessesinfo: you add these
    int tickets;
};

struct array {                  // sample: kernel/array.h
    int len;
    int array[15];
};

extern struct proc proc[NPROC];
extern struct spinlock wait_lock;

struct proc *myproc(void);
void argint(int n, int *ip);
void argaddr(int n, uint64 *ip);
void acquire(struct spinlock *lk);
void release(struct spinlock *lk);
void freeproc(struct proc *p);
int killed(struct proc *p);
int kkill(int pid);
void sleep_prepare(void *chan);
void sleep(void);
int copyin(pagetable_t pt, uint64 psz, char *dst, uint64 srcva, uint64 len);
int copyout(pagetable_t pt, uint64 psz, uint64 dstva, char *src, uint64 len);
int printk(char *fmt, ...);

struct processes_info {         // getprocessesinfo: kernel/processesinfo.h
    int num_processes;
    int pids[NPROC];
    int times_scheduled[NPROC];
    int tickets[NPROC];
};
#endif
