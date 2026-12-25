#include "disk.h"
#include "answer.c"

static struct inode ino;

static void set(uint b, int i, uint value)
{
    ((uint *)disk[b])[i] = value;
}

static void run(const char *text)
{
    now = text;
    itrunc(&ino);
    finish();
    for (int i = 0; i < NDIRECT + 3; i++)
        want(ino.addrs[i] == 0, "%s: ip->addrs[%d] must be 0 at the end", now, i);
    want(ino.size == 0, "%s: the size must be 0", now);
    want(blocks_used() == 0, "%s: %d block(s) are never freed", now, blocks_used());
}

// slot 11 or 12: entries first[] of the first index block, each with entries second[]
static void tree(int slot, const int *first, int n1, const int *second, int n2)
{
    uint top = ino.addrs[slot] = balloc(1);
    for (int i = 0; i < n1; i++) {
        uint mid = balloc(1);
        set(top, first[i], mid);
        for (int k = 0; k < n2; k++)
            set(mid, second[k], balloc(1));
    }
}

static void empty(void)
{
    fresh();
    memset(&ino, 0, sizeof ino);
    ino.dev = 1;
    ino.size = 12345;
}

int main(void)
{
    static const int one[] = {0}, some[] = {0, 7, 255};
    static int all[256];
    for (int i = 0; i < 256; i++)
        all[i] = i;

    empty();
    run("an empty file");

    empty();
    for (int i = 0; i < NDIRECT; i++)
        ino.addrs[i] = balloc(1);
    ino.addrs[10] = balloc(1);
    set(ino.addrs[10], 3, balloc(1));
    run("a file without slots 11 and 12");

    empty();
    tree(11, one, 1, one, 1);
    run("1 data block in slot 11");

    empty();
    tree(12, one, 1, one, 1);
    run("1 data block in slot 12, slot 11 empty");

    empty();
    tree(11, some, 3, some, 3);
    tree(12, some, 3, some, 3);
    run("slots 11 and 12, entries 0, 7 and 255 in use");

    empty();
    tree(11, some, 1, all, 256);
    run("a full second index block");

    empty();
    tree(12, all, 256, one, 1);
    run("a full first index block");
    return 0;
}
