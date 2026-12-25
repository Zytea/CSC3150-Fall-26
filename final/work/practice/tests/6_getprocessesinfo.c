#include "6_xv6_gapC_fake.h"
#include "answer.c"

#define INFO (UBASE + 256)          // the user's struct processes_info

static struct processes_info got;

static int call(void)
{
    args[0] = INFO;
    memset(umem + 256, 0x7f, sizeof(got));
    int r = (int)sys_getprocessesinfo();
    nolocks();
    memcpy(&got, umem + 256, sizeof(got));
    return r;
}

static void mkt(int i, int pid, enum procstate st, int sched, int tickets)
{
    struct proc *q = mk(i, pid, &proc[0], st);
    q->times_scheduled = sched;
    q->tickets = tickets;
}

// pid at some element i < num_processes, with these values
static void has(int pid, int sched, int tickets)
{
    for (int i = 0; i < got.num_processes && i < NPROC; i++) {
        if (got.pids[i] == pid) {
            want(got.times_scheduled[i] == sched && got.tickets[i] == tickets, "%s: rule 2: pid %d: want times_scheduled %d, tickets %d at the same element, got %d, %d", now, pid, sched, tickets, got.times_scheduled[i], got.tickets[i]);
            return;
        }
    }
    fail("%s: rule 1: pid %d is missing from pids[0 .. num_processes - 1]", now, pid);
}

int main(void)
{
    int r;

    fresh("getprocessesinfo(&info)");
    sys_getprocessesinfo();
    want(fetched > 0, "not started");

    fresh("getprocessesinfo(&info): init, the caller, pid 3 in slot 5, a zombie pid 4 in slot 9");
    proc[0].times_scheduled = 30;
    proc[0].tickets = 1;
    proc[1].times_scheduled = 12;
    proc[1].tickets = 10;
    mkt(5, 3, RUNNABLE, 7, 100);
    mkt(9, 4, ZOMBIE, 2, 5);
    mkt(20, 0, UNUSED, 99, 99);
    r = call();
    want(r == 0, "%s: rule 3: want 0, got %d", now, r);
    want(got.num_processes == 4, "%s: rule 1: every slot that is not UNUSED: want num_processes 4, got %d", now, got.num_processes);
    has(1, 30, 1);
    has(2, 12, 10);
    has(3, 7, 100);
    has(4, 2, 5);

    fresh("getprocessesinfo(&info): 40 processes");
    for (int i = 2; i < 40; i++)
        mkt(i, 100 + i, SLEEPING, i, 2 * i);
    r = call();
    want(r == 0 && got.num_processes == 40, "%s: rule 1: want 0 and num_processes 40, got %d, %d", now, r, got.num_processes);
    has(139, 39, 78);
    has(102, 2, 4);

    fresh("getprocessesinfo(bad address)");
    args[0] = 0x900000;
    r = (int)sys_getprocessesinfo();
    nolocks();
    want(r == -1, "%s: rule 3: copyout fails: want -1, got %d", now, r);
    return 0;
}
