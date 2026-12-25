#include "disk.h"
static struct inode saved;          // what iupdate wrote last
static int is_index[NBLOCKS];       // set by set(): blocks that hold block numbers

// rule 6: an index block is freed only after every block it lists
static void children_first(uint b)
{
    for (int i = 0; b < NBLOCKS && is_index[b] && i < NINDIRECT; i++) {
        uint c = ((uint *)disk[b])[i];
        want(c == 0 || c >= NBLOCKS || !used[c],
             "%s: index block %u is freed before block %u it lists: rule 6, children first", now, b, c);
    }
}
#define iupdate(ip) (saved = *(ip), iupdate(ip))
#define bfree(dev, b) (children_first(b), bfree(dev, b))
#include "answer.c"
#undef iupdate
#undef bfree

static struct inode ino;

static void set(uint b, int i, uint value)
{
    ((uint *)disk[b])[i] = value;
    is_index[b] = 1;
}

static void run(const char *text)
{
    now = text;
    saved = ino;
    itrunc(&ino);
    finish();
    want(memcmp(&saved, &ino, sizeof ino) == 0, "%s: the final inode is not saved: rule 7 ends with iupdate(ip)", now);
    for (int i = 0; i < NDIRECT + 3; i++)
        want(ino.addrs[i] == 0, "%s: ip->addrs[%d] must be 0 at the end (rule 7)", now, i);
    want(ino.size == 0, "%s: the size must be 0", now);
    want(blocks_used() == 0, "%s: %d block(s) are never freed (rule 6: every nonzero entry)", now, blocks_used());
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
    memset(is_index, 0, sizeof is_index);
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

    empty();
    ino.addrs[10] = balloc(1);
    set(ino.addrs[10], 255, balloc(1));
    tree(11, some, 3, some, 3);
    tree(12, one, 1, one, 1);
    run("slots 10, 11 and 12, entry 255 of slot 10 in use");
    return 0;
}
