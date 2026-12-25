#include "locks.h"
#include "answer.c"

static rwlock_monitor_t rw;
static int slept;

static void fresh(int AR, int WR, int AW, int WW)
{
    memset(&rw, 0, sizeof rw);
    held = 0;
    pthread_mutex_init(&rw.m, 0);
    pthread_cond_init(&rw.ok_to_read, 0);
    pthread_cond_init(&rw.ok_to_write, 0);
    rw.AR = AR;
    rw.WR = WR;
    rw.AW = AW;
    rw.WW = WW;
    guard(&rw.AR, (char *)&rw.WW + sizeof rw.WW - (char *)&rw.AR);
    slept = 0;
}

static void state(int AR, int WR, int AW, int WW)
{
    want(rw.AR == AR, "%s: want AR = %d, got %d", now, AR, rw.AR);
    want(rw.WR == WR, "%s: want WR = %d, got %d", now, WR, rw.WR);
    want(rw.AW == AW, "%s: want AW = %d, got %d", now, AW, rw.AW);
    want(rw.WW == WW, "%s: want WW = %d, got %d", now, WW, rw.WW);
}

static void woken(int readers, int writers)
{
    want(rw.ok_to_read.signals == 0, "%s: wake ALL waiting readers (broadcast, not signal)", now);
    want(rw.ok_to_read.broadcasts == readers, readers ?
         "%s: wake the waiting readers (broadcast on ok_to_read)" : "%s: do not wake the readers", now);
    want(rw.ok_to_write.signals + rw.ok_to_write.broadcasts == writers, writers ?
         "%s: wake one waiting writer (signal ok_to_write)" : "%s: do not wake a writer", now);
    want(rw.ok_to_write.broadcasts == 0, "%s: only one writer can go in: signal, not broadcast", now);
}

static void reader_may_go(void *on)
{
    want(on == &rw.ok_to_read, "%s: a reader sleeps on ok_to_read", now);
    want(rw.WR == 1, "%s: count the reader in WR while it sleeps", now);
    if (++slept == 2) {               // the first wake-up comes too early
        rw.AW = 0;
        rw.WW = 0;
    }
}

static void writer_may_go(void *on)
{
    want(on == &rw.ok_to_write, "%s: a writer sleeps on ok_to_write", now);
    want(rw.WW == 1, "%s: count the writer in WW while it sleeps", now);
    if (++slept == 2) {               // the first wake-up comes too early
        rw.AR = 0;
        rw.AW = 0;
    }
}

int main(void)
{
    fresh(0, 0, 0, 0);
    start("rwm_rlock, nobody inside");
    rwm_rlock(&rw);
    finish();
    state(1, 0, 0, 0);

    fresh(2, 0, 0, 0);
    start("rwm_rlock, 2 readers inside");
    rwm_rlock(&rw);
    finish();
    state(3, 0, 0, 0);

    fresh(0, 0, 1, 0);
    start("rwm_rlock, a writer inside");
    others = reader_may_go;
    rwm_rlock(&rw);
    finish();
    want(slept > 0, "%s: the reader must wait", now);
    want(slept > 1, "%s: after a wake-up, check again (while, not if)", now);
    state(1, 0, 0, 0);

    fresh(1, 0, 0, 1);
    start("rwm_rlock, 1 reader inside, 1 writer waiting (the writer goes first)");
    others = reader_may_go;
    rwm_rlock(&rw);
    finish();
    want(slept > 0, "%s: a waiting writer goes first: the reader must wait", now);
    state(2, 0, 0, 0);

    fresh(2, 0, 0, 1);
    start("rwm_runlock, 1 more reader inside, 1 writer waiting");
    rwm_runlock(&rw);
    finish();
    state(1, 0, 0, 1);
    woken(0, 0);

    fresh(1, 2, 0, 1);
    start("rwm_runlock, the last reader, 1 writer and 2 readers waiting");
    rwm_runlock(&rw);
    finish();
    state(0, 2, 0, 1);
    woken(0, 1);

    fresh(1, 0, 0, 2);
    start("rwm_runlock, the last reader, 2 writers waiting");
    rwm_runlock(&rw);
    finish();
    state(0, 0, 0, 2);
    woken(0, 1);

    fresh(1, 0, 0, 0);
    start("rwm_runlock, the last reader, nobody waiting");
    rwm_runlock(&rw);
    finish();
    state(0, 0, 0, 0);
    woken(0, 0);

    fresh(0, 0, 0, 0);
    start("rwm_wlock, nobody inside");
    rwm_wlock(&rw);
    finish();
    state(0, 0, 1, 0);

    fresh(0, 3, 0, 0);
    start("rwm_wlock, nobody inside, 3 readers waiting");
    rwm_wlock(&rw);
    finish();
    state(0, 3, 1, 0);

    fresh(2, 0, 0, 0);
    start("rwm_wlock, 2 readers inside");
    others = writer_may_go;
    rwm_wlock(&rw);
    finish();
    want(slept > 0, "%s: the writer must wait", now);
    state(0, 0, 1, 0);

    fresh(1, 0, 0, 0);
    start("rwm_wlock, 1 reader inside");
    others = writer_may_go;
    rwm_wlock(&rw);
    finish();
    want(slept > 0, "%s: the writer must wait", now);
    want(slept > 1, "%s: after a wake-up, check again (while, not if)", now);
    state(0, 0, 1, 0);

    fresh(0, 0, 1, 0);
    start("rwm_wlock, a writer inside");
    others = writer_may_go;
    rwm_wlock(&rw);
    finish();
    want(slept > 0, "%s: the writer must wait", now);
    state(0, 0, 1, 0);

    fresh(0, 2, 1, 1);
    start("rwm_wunlock, 2 readers and 1 writer waiting (the writer goes first)");
    rwm_wunlock(&rw);
    finish();
    state(0, 2, 0, 1);
    woken(0, 1);

    fresh(0, 2, 1, 0);
    start("rwm_wunlock, only 2 readers waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 2, 0, 0);
    woken(1, 0);

    fresh(0, 0, 1, 1);
    start("rwm_wunlock, only 1 writer waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 0, 0, 1);
    woken(0, 1);

    fresh(0, 0, 1, 0);
    start("rwm_wunlock, nobody waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 0, 0, 0);
    woken(0, 0);
    return 0;
}
