#include "fail.h"
#include "answer.c"

static const char *picture(struct frame *f, int at, int lru)
{
    static char text[2][160];
    static int k;
    char *t = text[k = !k];
    t[0] = 0;
    for (int i = 0; i < NFRAMES; i++) {
        size_t n = strlen(t);
        if (f[i].page < 0)
            snprintf(t + n, 160 - n, " [free]");
        else if (lru)
            snprintf(t + n, 160 - n, " [page %d, time %d]", f[i].page, f[i].time);
        else
            snprintf(t + n, 160 - n, " [page %d]", f[i].page);
    }
    size_t n = strlen(t);
    if (lru)
        snprintf(t + n, 160 - n, ", now %d", at);
    else
        snprintf(t + n, 160 - n, ", hand at %d", at);
    return t;
}

// at: the hand for FIFO, now for LRU
static int right(struct frame *f, int *at, int page, int lru)
{
    if (lru)
        ++*at;
    for (int i = 0; i < NFRAMES; i++) {
        if (f[i].page == page) {
            if (lru)
                f[i].time = *at;
            return 1;
        }
    }
    if (!lru) {
        f[*at].page = page;
        *at = (*at + 1) % NFRAMES;
        return 0;
    }
    int v = 0;
    for (int i = 1; i < NFRAMES; i++)
        if (f[i].time < f[v].time)
            v = i;
    f[v].page = page;
    f[v].time = *at;
    return 0;
}

static void empty(void)
{
    for (int i = 0; i < NFRAMES; i++)
        frame[i] = (struct frame){-1, 0, 0};
    hand = 0;
    now = 0;
}

static int faults(int lru, const int *pages, int n)
{
    int count = 0;
    empty();
    for (int i = 0; i < n; i++)
        count += (lru ? lru_use(pages[i]) : fifo_use(pages[i])) == 0;
    return count;
}

int main(void)
{
    srand(1);
    for (int lru = 0; lru < 2; lru++) {
        const char *name = lru ? "lru_use" : "fifo_use";
        for (int round = 0; round < 300; round++) {
            struct frame ok[NFRAMES];
            int at = 0;
            empty();
            memcpy(ok, frame, sizeof ok);
            for (int i = 0; i < 20; i++) {
                char before[160];
                int page = rand() % 5;
                snprintf(before, sizeof before, "%s", picture(ok, at, lru));
                int hit = right(ok, &at, page, lru);
                int got = lru ? lru_use(page) : fifo_use(page);
                int mine = lru ? now : hand;
                want(lru || now == 0, "fifo_use(%d): FIFO has no time: want now 0, got %d",
                     page, now);
                want(got == hit, "%s(%d) with%s: that is a %s: return %d, not %d",
                     name, page, before, hit ? "hit" : "page fault", hit, got);
                int same = mine == at;
                for (int k = 0; k < NFRAMES; k++)
                    same = same && frame[k].page == ok[k].page
                           && (!lru || frame[k].time == ok[k].time);
                want(same, "%s(%d) with%s:\nwant%s\ngot %s", name, page, before,
                     picture(ok, at, lru), picture(frame, mine, lru));
            }
        }
    }

    // Lec 18: A B C A B D A D B C B, FIFO 7, LRU 5
    int s1[] = {1, 2, 3, 1, 2, 4, 1, 4, 2, 3, 2};
    // A B C A D B A E B A C: FIFO 8, LRU 7
    int s2[] = {1, 2, 3, 1, 4, 2, 1, 5, 2, 1, 3};
    // 1 2 3 1 4 1: FIFO 5, LRU 4
    int s3[] = {1, 2, 3, 1, 4, 1};
    int got;
    empty();
    for (int i = 0; i < 103; i++)
        lru_use(i % 3);
    lru_use(3);
    want(frame[1].page == 3, "lru_use(3) after 0 1 2 cycled 103 times (times 103 101 102): "
         "want page 3 in frame 1 (time 101), got%s", picture(frame, now, 1));
    want((got = faults(0, s1, 11)) == 7, "FIFO on A B C A B D A D B C B: want 7 faults, got %d", got);
    want((got = faults(1, s1, 11)) == 5, "LRU on A B C A B D A D B C B: want 5 faults, got %d", got);
    want((got = faults(0, s2, 11)) == 8, "FIFO on A B C A D B A E B A C: want 8 faults, got %d", got);
    want((got = faults(1, s2, 11)) == 7, "LRU on A B C A D B A E B A C: want 7 faults, got %d", got);
    want((got = faults(0, s3, 6)) == 5, "FIFO on 1 2 3 1 4 1: want 5 faults, got %d", got);
    want((got = faults(1, s3, 6)) == 4, "LRU on 1 2 3 1 4 1: want 4 faults, got %d", got);
    return 0;
}
