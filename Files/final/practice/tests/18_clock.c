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
            snprintf(t + n, 120 - n, " [empty]");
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
    f[*at] = (struct frame){page, 1};
    *at = (*at + 1) % NFRAMES;
    return 0;
}

static void empty(void)
{
    for (int i = 0; i < NFRAMES; i++)
        frame[i] = (struct frame){-1, 0};
    hand = 0;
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
            int hit = right(ok, &at, page), got = use_page(page);
            want(got == hit, "use_page(%d) with%s: that is a %s: return %d, not %d",
                 page, before, hit ? "hit" : "page fault", hit, got);
            for (int k = 0; k < NFRAMES; k++)
                want(frame[k].page == ok[k].page && frame[k].use == ok[k].use && hand == at,
                     "use_page(%d) with%s:\nwant%s\ngot %s", page, before, picture(ok, at), picture(frame, hand));
        }
    }

    int pages[] = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5}, n = 12, faults = 0, at = 0;
    struct frame ok[NFRAMES];
    empty();
    memcpy(ok, frame, sizeof ok);
    for (int i = 0; i < n; i++)
        faults += !right(ok, &at, pages[i]);
    int got = count_faults(pages, n);
    want(got == faults, "count_faults(1 2 3 4 1 2 5 1 2 3 4 5): want %d, got %d", faults, got);
    empty();
    got = count_faults(pages, 0);
    want(got == 0, "count_faults of no pages: want 0, got %d", got);
    return 0;
}
