#include "fail.h"
#include "answer.c"

static const char *picture(struct frame *f, int at)
{
    static char text[2][120];
    static int k;
    char *t = text[k = !k];
    t[0] = 0;
    for (int i = 0; i < NFRAMES; i++) {
        size_t n = strlen(t);
        if (f[i].page < 0)
            snprintf(t + n, 120 - n, " [free]");
        else
            snprintf(t + n, 120 - n, " [page %d, use %d]", f[i].page, f[i].use);
    }
    size_t n = strlen(t);
    snprintf(t + n, 120 - n, ", hand at %d", at);
    return t;
}

static int right(struct frame *f, int *at, int page)
{
    for (int i = 0; i < NFRAMES; i++) {
        if (f[i].page == page) {
            f[i].use = 1;
            return 1;
        }
    }
    while (f[*at].use) {
        f[*at].use = 0;
        *at = (*at + 1) % NFRAMES;
    }
    f[*at] = (struct frame){page, 1, 0};
    *at = (*at + 1) % NFRAMES;
    return 0;
}

static void empty(void)
{
    for (int i = 0; i < NFRAMES; i++)
        frame[i] = (struct frame){-1, 0, 0};
    hand = 0;
    now = 0;
}

int main(void)
{
    srand(1);
    for (int round = 0; round < 300; round++) {
        struct frame ok[NFRAMES];
        int at = 0;
        empty();
        memcpy(ok, frame, sizeof ok);

        for (int i = 0; i < 20; i++) {
            char before[120];
            int page = 1 + rand() % 5;
            snprintf(before, sizeof before, "%s", picture(ok, at));
            int hit = right(ok, &at, page), got = clock_use(page);
            want(got == hit, "clock_use(%d) with%s: that is a %s: return %d, not %d",
                 page, before, hit ? "hit" : "page fault", hit, got);
            for (int k = 0; k < NFRAMES; k++)
                want(frame[k].page == ok[k].page && frame[k].use == ok[k].use && hand == at,
                     "clock_use(%d) with%s:\nwant%s\ngot %s", page, before, picture(ok, at),
                     picture(frame, hand));
        }
    }

    // A B C A D B A E B A C, the page's worked reference stream: 8 faults
    int pages[] = {1, 2, 3, 1, 4, 2, 1, 5, 2, 1, 3}, n = 11;
    empty();
    int got = count_faults(pages, n);
    want(got == 8, "count_faults(A B C A D B A E B A C): want 8, got %d", got);
    want(frame[0].page == 2 && frame[1].page == 3 && frame[2].page == 1 && hand == 2,
         "after A B C A D B A E B A C: want [B, use 0] [C, use 1] [A, use 0], hand at 2, got%s",
         picture(frame, hand));
    want(frame[0].use == 0 && frame[1].use == 1 && frame[2].use == 0,
         "after A B C A D B A E B A C: want use bits 0 1 0, got%s", picture(frame, hand));
    got = count_faults(pages, 1);
    want(got == 0 && hand == 2 && frame[2].use == 1,
         "count_faults(A) after A B C A D B A E B A C: A is resident: want 0 faults, A's use 1, "
         "hand at 2, got %d faults,%s", got, picture(frame, hand));
    empty();
    want(clock_use(0) == 0, "clock_use(0) with all frames free: page 0 is a page: want a fault");
    want(clock_use(0) == 1 && hand == 1, "clock_use(0) again: page 0 is in frame 0: want a hit, "
         "got%s", picture(frame, hand));
    empty();
    got = count_faults(pages, 0);
    want(got == 0, "count_faults of no pages: want 0, got %d", got);
    return 0;
}
