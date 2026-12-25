#include "locks.h"
#include "answer.c"

static rwlock_monitor_t rw;
static int slept;

static void fresh(int AR, int WR, int WW, int AW)
{
    memset(&rw, 0, sizeof rw);
    held = 0;
    pthread_mutex_init(&rw.m, 0);
    pthread_cond_init(&rw.ok_to_read, 0);
    sem_init(&rw.wlock, 0, 0);
    rw.AR = AR;
    rw.WR = WR;
    rw.AW = AW;
    rw.WW = WW;
    guard(&rw.AR, (char *)&rw.WW + sizeof rw.WW - (char *)&rw.AR);
    slept = 0;
}

static void state(int AR, int WR, int WW, int AW)
{
    want(rw.AR == AR, "%s: want AR = %d, got %d", now, AR, rw.AR);
    want(rw.WR == WR, "%s: want WR = %d, got %d", now, WR, rw.WR);
    want(rw.WW == WW, "%s: want WW = %d, got %d", now, WW, rw.WW);
    want(rw.AW == AW, "%s: want AW = %d, got %d", now, AW, rw.AW);
}

static void woken(int posts, int broadcasts)
{
    want(rw.ok_to_read.signals == 0, "%s: pthread_cond_signal wakes one reader, all of them may go", now);
    want(rw.ok_to_read.broadcasts == broadcasts, broadcasts ?
         "%s: wake all waiting readers (broadcast on ok_to_read)" :
         "%s: do not wake the readers", now);
    want(rw.wlock.posts == posts, posts ?
         "%s: wake one waiting writer (post to wlock)" :
         "%s: do not post to wlock", now);
}

static void writer_leaves(void *on)
{
    want(on == &rw.ok_to_read, "%s: a reader sleeps on ok_to_read", now);
    want(rw.WR == 1, "%s: count the reader in WR while it sleeps", now);
    want(rw.AR == 0, "%s: the reader is not active while it sleeps", now);
    if (++slept == 2)                 // the first wake-up comes too early
        rw.AW = 0;
}

static void all_leave(void *on)
{
    want(on == &rw.wlock, "%s: a writer sleeps on wlock", now);
    want(rw.WW == 1, "%s: count the writer in WW while it sleeps", now);
    if (++slept == 2) {               // the first wake-up comes too early
        rw.AW = 0;
        rw.AR = 0;
    }
    rw.wlock.value++;
}

int main(void)
{
    fresh(0, 0, 0, 0);
    start("rwm_rlock, nobody inside");
    rwm_rlock(&rw);
    finish();
    state(1, 0, 0, 0);

    fresh(1, 0, 1, 0);
    start("rwm_rlock, 1 reader inside, 1 writer waiting (a reader goes first)");
    rwm_rlock(&rw);
    finish();
    state(2, 0, 1, 0);

    fresh(0, 0, 0, 1);
    start("rwm_rlock, a writer inside");
    others = writer_leaves;
    rwm_rlock(&rw);
    finish();
    want(slept > 0, "%s: the reader must wait", now);
    want(slept > 1, "%s: after a wake-up, check again if a writer is active (while, not if)", now);
    state(1, 0, 0, 0);

    fresh(2, 0, 1, 0);
    start("rwm_runlock, 1 more reader inside, 1 writer waiting");
    rwm_runlock(&rw);
    finish();
    state(1, 0, 1, 0);
    woken(0, 0);

    fresh(1, 0, 1, 0);
    start("rwm_runlock, the last reader, 1 writer waiting");
    rwm_runlock(&rw);
    finish();
    state(0, 0, 1, 0);
    woken(1, 0);

    fresh(1, 0, 2, 0);
    start("rwm_runlock, the last reader, 2 writers waiting");
    rwm_runlock(&rw);
    finish();
    state(0, 0, 2, 0);
    woken(1, 0);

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
    state(0, 0, 0, 1);

    fresh(0, 0, 1, 0);
    start("rwm_wlock, nobody inside, another writer waiting");
    rwm_wlock(&rw);
    finish();
    state(0, 0, 1, 1);

    fresh(2, 0, 0, 0);
    start("rwm_wlock, 2 readers inside");
    others = all_leave;
    rwm_wlock(&rw);
    finish();
    want(slept > 0, "%s: the writer must wait", now);
    state(0, 0, 0, 1);

    fresh(1, 0, 0, 0);
    start("rwm_wlock, 1 reader inside");
    others = all_leave;
    rwm_wlock(&rw);
    finish();
    want(slept > 0, "%s: the writer must wait", now);
    want(slept > 1, "%s: after a wake-up, check again if someone is inside (while, not if)", now);
    state(0, 0, 0, 1);

    fresh(0, 0, 0, 1);
    start("rwm_wlock, a writer inside");
    others = all_leave;
    rwm_wlock(&rw);
    finish();
    want(slept > 0, "%s: the writer must wait", now);
    state(0, 0, 0, 1);

    fresh(0, 2, 1, 1);
    start("rwm_wunlock, 2 readers and 1 writer waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 2, 1, 0);
    woken(0, 1);

    fresh(0, 1, 1, 1);
    start("rwm_wunlock, 1 reader and 1 writer waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 1, 1, 0);
    woken(0, 1);

    fresh(0, 0, 1, 1);
    start("rwm_wunlock, only 1 writer waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 0, 1, 0);
    woken(1, 0);

    fresh(0, 2, 0, 1);
    start("rwm_wunlock, only 2 readers waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 2, 0, 0);
    woken(0, 1);

    fresh(0, 0, 0, 1);
    start("rwm_wunlock, nobody waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 0, 0, 0);
    want(rw.wlock.posts == 0, "%s: do not post to wlock", now);

    memset(&rw, 0x55, sizeof rw);
    guarded = 0;
    start("rwm_init");
    want(rwm_init(&rw) == 0, "%s: return 0", now);
    want(rw.m.ok == 1 && rw.ok_to_read.ok == 1 && rw.wlock.ok == 1,
         "%s: initialize m, ok_to_read and wlock", now);
    want(rw.wlock.value == 0, "%s: wlock starts at 0: a writer sleeps until someone posts", now);
    state(0, 0, 0, 0);
    start("rwm_destroy");
    rwm_destroy(&rw);
    want(!rw.m.ok && !rw.ok_to_read.ok && !rw.wlock.ok, "%s: destroy m, ok_to_read and wlock", now);
    return 0;
}
