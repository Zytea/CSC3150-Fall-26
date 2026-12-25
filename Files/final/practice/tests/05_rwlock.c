#include "locks.h"
#include "answer.c"

static rwlock_t rw;
static int slept;

static void fresh(int readers, int readers_waiting, int writers_waiting, bool writer_active)
{
    memset(&rw, 0, sizeof rw);
    held = 0;
    pthread_mutex_init(&rw.m, 0);
    pthread_cond_init(&rw.ok_to_read, 0);
    sem_init(&rw.wlock, 0, 0);
    rw.readers = readers;
    rw.readers_waiting = readers_waiting;
    rw.writers_waiting = writers_waiting;
    rw.writer_active = writer_active;
    guard(&rw.readers, (char *)&rw.ok_to_read - (char *)&rw.readers);
    slept = 0;
}

static void state(int readers, int readers_waiting, int writers_waiting, bool writer_active)
{
    want(rw.readers == readers, "%s: want readers = %d, got %d", now, readers, rw.readers);
    want(rw.readers_waiting == readers_waiting, "%s: want readers_waiting = %d, got %d",
         now, readers_waiting, rw.readers_waiting);
    want(rw.writers_waiting == writers_waiting, "%s: want writers_waiting = %d, got %d",
         now, writers_waiting, rw.writers_waiting);
    want(rw.writer_active == writer_active, "%s: want writer_active = %s, got %s",
         now, writer_active ? "true" : "false", rw.writer_active ? "true" : "false");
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
    want(rw.readers_waiting == 1, "%s: count the reader in readers_waiting while it sleeps", now);
    want(rw.readers == 0, "%s: the reader is not active while it sleeps", now);
    if (++slept == 2)                 // the first wake-up comes too early
        rw.writer_active = false;
}

static void all_leave(void *on)
{
    want(on == &rw.wlock, "%s: a writer sleeps on wlock", now);
    want(rw.writers_waiting == 1, "%s: count the writer in writers_waiting while it sleeps", now);
    if (++slept == 2) {               // the first wake-up comes too early
        rw.writer_active = false;
        rw.readers = 0;
    }
    rw.wlock.value++;
}

int main(void)
{
    fresh(0, 0, 0, false);
    start("rw_rlock, nobody inside");
    rw_rlock(&rw);
    finish();
    state(1, 0, 0, false);

    fresh(1, 0, 1, false);
    start("rw_rlock, 1 reader inside, 1 writer waiting (a reader goes first)");
    rw_rlock(&rw);
    finish();
    state(2, 0, 1, false);

    fresh(0, 0, 0, true);
    start("rw_rlock, a writer inside");
    others = writer_leaves;
    rw_rlock(&rw);
    finish();
    want(slept > 0, "%s: the reader must wait", now);
    want(slept > 1, "%s: after a wake-up, check again if a writer is active (while, not if)", now);
    state(1, 0, 0, false);

    fresh(2, 0, 1, false);
    start("rw_runlock, 1 more reader inside, 1 writer waiting");
    rw_runlock(&rw);
    finish();
    state(1, 0, 1, false);
    woken(0, 0);

    fresh(1, 0, 1, false);
    start("rw_runlock, the last reader, 1 writer waiting");
    rw_runlock(&rw);
    finish();
    state(0, 0, 1, false);
    woken(1, 0);

    fresh(1, 0, 0, false);
    start("rw_runlock, the last reader, nobody waiting");
    rw_runlock(&rw);
    finish();
    state(0, 0, 0, false);
    woken(0, 0);

    fresh(0, 0, 0, false);
    start("rw_wlock, nobody inside");
    rw_wlock(&rw);
    finish();
    state(0, 0, 0, true);

    fresh(1, 0, 0, false);
    start("rw_wlock, 1 reader inside");
    others = all_leave;
    rw_wlock(&rw);
    finish();
    want(slept > 0, "%s: the writer must wait", now);
    want(slept > 1, "%s: after a wake-up, check again if someone is inside (while, not if)", now);
    state(0, 0, 0, true);

    fresh(0, 0, 0, true);
    start("rw_wlock, a writer inside");
    others = all_leave;
    rw_wlock(&rw);
    finish();
    want(slept > 0, "%s: the writer must wait", now);
    state(0, 0, 0, true);

    fresh(0, 2, 1, true);
    start("rw_wunlock, 2 readers and 1 writer waiting");
    rw_wunlock(&rw);
    finish();
    state(0, 2, 1, false);
    woken(0, 1);

    fresh(0, 1, 1, true);
    start("rw_wunlock, 1 reader and 1 writer waiting");
    rw_wunlock(&rw);
    finish();
    state(0, 1, 1, false);
    woken(0, 1);

    fresh(0, 0, 1, true);
    start("rw_wunlock, only 1 writer waiting");
    rw_wunlock(&rw);
    finish();
    state(0, 0, 1, false);
    woken(1, 0);

    fresh(0, 0, 0, true);
    start("rw_wunlock, nobody waiting");
    rw_wunlock(&rw);
    finish();
    state(0, 0, 0, false);
    want(rw.wlock.posts == 0, "%s: do not post to wlock", now);
    return 0;
}
