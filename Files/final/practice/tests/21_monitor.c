#include "locks.h"
#include "answer.c"

#define WRITER RWM_PHASE_WRITER
#define READER RWM_PHASE_READER

static rwlock_monitor_t rw;
static int slept;

static void fresh(int AR, int WR, int AW, int WW, int batch, int phase)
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
    rw.writer_batch_count = batch;
    rw.phase = phase;
    guard(&rw.AR, sizeof rw - ((char *)&rw.AR - (char *)&rw));
    slept = 0;
}

static void state(int AR, int WR, int AW, int WW, int batch, int phase)
{
    want(rw.AR == AR, "%s: want AR = %d, got %d", now, AR, rw.AR);
    want(rw.WR == WR, "%s: want WR = %d, got %d", now, WR, rw.WR);
    want(rw.AW == AW, "%s: want AW = %d, got %d", now, AW, rw.AW);
    want(rw.WW == WW, "%s: want WW = %d, got %d", now, WW, rw.WW);
    want(rw.writer_batch_count == batch, "%s: want writer_batch_count = %d, got %d",
         now, batch, rw.writer_batch_count);
    want(rw.phase == phase, "%s: want the %s phase, got the %s phase", now,
         phase == READER ? "reader" : "writer", rw.phase == READER ? "reader" : "writer");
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
    want(rw.WR == 1 && rw.AR == 0, "%s: while the reader sleeps, want WR = 1, AR = 0, got WR = %d, AR = %d",
         now, rw.WR, rw.AR);
    if (++slept == 2) {               // the first wake-up comes too early
        rw.AW = 0;
        rw.WW = 0;
    }
}

static void reader_phase_starts(void *on)
{
    want(on == &rw.ok_to_read, "%s: a reader sleeps on ok_to_read", now);
    slept++;
    rw.phase = READER;
}

static void writer_may_go(void *on)
{
    want(on == &rw.ok_to_write, "%s: a writer sleeps on ok_to_write", now);
    want(rw.WW == 1, "%s: count the writer in WW while it sleeps", now);
    if (++slept == 2) {               // the first wake-up comes too early
        rw.AR = 0;
        rw.AW = 0;
        rw.WR = 0;
        rw.phase = WRITER;
    }
}

int main(void)
{
    fresh(0, 0, 0, 0, 0, WRITER);
    start("rwm_rlock, nobody inside");
    rwm_rlock(&rw);
    finish();
    state(1, 0, 0, 0, 0, WRITER);

    fresh(0, 0, 1, 0, 0, WRITER);
    start("rwm_rlock, a writer inside");
    others = reader_may_go;
    rwm_rlock(&rw);
    finish();
    want(slept > 0, "%s: the reader must wait", now);
    want(slept > 1, "%s: after a wake-up, check again (while, not if)", now);
    state(1, 0, 0, 0, 0, WRITER);

    fresh(0, 0, 1, 0, 0, READER);
    start("rwm_rlock, a writer inside, reader phase");
    others = reader_may_go;
    rwm_rlock(&rw);
    finish();
    want(slept > 0, "%s: the reader must wait", now);

    fresh(0, 0, 0, 1, 0, WRITER);
    start("rwm_rlock, a writer waiting, writer phase");
    others = reader_phase_starts;
    rwm_rlock(&rw);
    finish();
    want(slept > 0, "%s: the reader must wait", now);
    state(1, 0, 0, 1, 0, WRITER);

    fresh(1, 1, 0, 1, 0, READER);
    start("rwm_rlock, reader phase, 1 more reader waiting");
    rwm_rlock(&rw);
    finish();
    state(2, 1, 0, 1, 0, READER);

    fresh(2, 0, 0, 1, 0, WRITER);
    start("rwm_runlock, 1 more reader inside, 1 writer waiting");
    rwm_runlock(&rw);
    finish();
    state(1, 0, 0, 1, 0, WRITER);
    woken(0, 0);

    fresh(1, 0, 0, 1, 0, WRITER);
    start("rwm_runlock, the last reader, 1 writer waiting");
    rwm_runlock(&rw);
    finish();
    state(0, 0, 0, 1, 0, WRITER);
    woken(0, 1);

    fresh(0, 0, 0, 0, 0, WRITER);
    start("rwm_wlock, nobody inside");
    rwm_wlock(&rw);
    finish();
    state(0, 0, 1, 0, 0, WRITER);

    fresh(1, 0, 0, 0, 0, WRITER);
    start("rwm_wlock, 1 reader inside");
    others = writer_may_go;
    rwm_wlock(&rw);
    finish();
    want(slept > 0, "%s: the writer must wait", now);
    want(slept > 1, "%s: after a wake-up, check again (while, not if)", now);
    state(0, 0, 1, 0, 0, WRITER);

    fresh(0, 0, 1, 0, 0, WRITER);
    start("rwm_wlock, a writer inside");
    others = writer_may_go;
    rwm_wlock(&rw);
    finish();
    want(slept > 0, "%s: the writer must wait", now);
    state(0, 0, 1, 0, 0, WRITER);

    fresh(0, 1, 0, 0, 0, READER);
    start("rwm_wlock, 1 reader waiting, reader phase");
    others = writer_may_go;
    rwm_wlock(&rw);
    finish();
    want(slept > 0, "%s: the writer must wait", now);

    fresh(0, 0, 0, 0, 0, READER);
    start("rwm_wlock, reader phase, but nobody inside or waiting");
    rwm_wlock(&rw);
    finish();
    state(0, 0, 1, 0, 0, READER);

    fresh(0, 1, 0, 0, 0, WRITER);
    start("rwm_wlock, 1 reader waiting, writer phase");
    rwm_wlock(&rw);
    finish();
    state(0, 1, 1, 0, 1, WRITER);

    fresh(0, 2, 1, 1, 2, WRITER);
    start("rwm_wunlock, batch full, 2 readers and 1 writer waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 2, 0, 1, 0, READER);
    woken(1, 0);

    fresh(0, 2, 1, 1, 1, WRITER);
    start("rwm_wunlock, batch not full, 2 readers and 1 writer waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 2, 0, 1, 1, WRITER);
    woken(0, 1);

    fresh(0, 2, 1, 0, 1, WRITER);
    start("rwm_wunlock, batch not full, only readers waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 2, 0, 0, 0, READER);
    woken(1, 0);

    fresh(0, 0, 1, 1, 0, WRITER);
    start("rwm_wunlock, only 1 writer waiting");
    rwm_wunlock(&rw);
    finish();
    state(0, 0, 0, 1, 0, WRITER);
    woken(0, 1);
    return 0;
}
