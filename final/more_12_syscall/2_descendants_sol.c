/* 12.2 solution: getDescendants(pid, maxDescendants, descendants) */
#include "proc.h"

uint64 sys_getDescendants(void)
{
    struct proc *p = myproc();
    struct proc *q, *a;
    int pid, maxDescendants;
    int descendants[NPROC];      // at most one per slot
    int total = 0;
    uint64 addr, len;

    argint(0, &pid);
    argint(1, &maxDescendants);
    argaddr(2, &addr);

    acquire(&wait_lock);         // guards every parent link
    for (q = proc; q < &proc[NPROC]; q++) {
        acquire(&q->lock);       // guards state
        if (q->state != UNUSED) {
            a = q;               // include q itself
            while (a != 0 && a->pid != pid)
                a = a->parent;
            if (a != 0) {        // q or an ancestor matched
                descendants[total] = q->pid;
                total++;
            }
        }
        release(&q->lock);
    }
    release(&wait_lock);

    if (total == 0)
        return -1;               // not found
    if (maxDescendants > total)  // fewer pids than fit
        maxDescendants = total;
    len = maxDescendants * sizeof(int);  // bytes to copy
    if (copyout(p->pagetable, p->sz, addr, (char *)descendants, len) < 0)
        return -1;               // bad address
    return total;                // even if fewer fit
}
