/*
 * 7.2  getprocessesinfo(&info)   (University of Virginia CS 4414, lottery)
 *
 * struct processes_info {                              kernel/processesinfo.h, given
 *     int num_processes;
 *     int pids[NPROC];
 *     int times_scheduled[NPROC];
 *     int tickets[NPROC];
 * };
 * struct proc: int times_scheduled (times the scheduler picked it), int tickets
 * uint64 sys_getprocessesinfo(void)                    kernel/sysproc.c
 *     getprocessesinfo(p): fills *p for every process that is not UNUSED:
 *       - num_processes = their number
 *       - element i of the arrays = process i
 *     Returns 0, or -1 for a bad address.
 *
 * Given (proc.h):
 *     proc[NPROC]
 *     struct proc *myproc(void)
 *     acquire, release
 *     void argaddr(int n, uint64 *ip)
 *     int copyout(pagetable_t pt, uint64 psz, uint64 dstva, char *src, uint64 len)
 *         - 0 or -1
 *
 * Solution: 2_getprocessesinfo_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 7.2
 */
#include "proc.h"

uint64 sys_getprocessesinfo(void)
{
    // TODO
    struct proc *p = myproc();
    struct proc *q;
    struct processes_info info;
    int total;
    uint64 addr;

    argaddr(0 ,&addr);

    total = 0;
    for ( q = proc; q < &proc[NPROC]; q++)
    {
        acquire(&q->lock);
        if (q->state != UNUSED) {
            info.pids[total] = q->pid;
            info.times_scheduled[total] = q->times_scheduled;
            info.tickets[total] = q->tickets;
            total++;
        }
        release(&q->lock);
    }
    info.num_processes = total;

    if(copyout(p->pagetable, p->sz, addr, (char *)&info, sizeof(info)) != 0) {
        return -1;
    }
    return 0;
    


}
