/* 7.2 solution: getprocessesinfo(&info) */
#include "proc.h"

uint64 sys_getprocessesinfo(void)
{
    struct proc *p = myproc();
    struct proc *q;
    struct processes_info info;
    uint64 addr;
    int total = 0;

    argaddr(0, &addr);

    for (q = proc; q < &proc[NPROC]; q++) {
        acquire(&q->lock);              // guards state
        if (q->state != UNUSED) {
            info.pids[total] = q->pid;  // no gaps for UNUSED slots
            info.times_scheduled[total] = q->times_scheduled;
            info.tickets[total] = q->tickets;
            total++;
        }
        release(&q->lock);
    }
    info.num_processes = total;

    if (copyout(p->pagetable, p->sz, addr, (char *)&info, sizeof(info)) < 0)
        return -1;                      // bad address
    return 0;
}
