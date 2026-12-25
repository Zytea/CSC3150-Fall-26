#include "disk.h"
#include "answer.c"

static struct inode ino;
static uint mapped_bn[16], mapped_addr[16];     // blocks mapped so far
static int nmapped;

static uint entry(uint b, int i)
{
    return b ? ((uint *)disk[b])[i] : 0;
}

// every block mapped before must still be found, at the same address
static void still(void)
{
    for (int i = 0; i < nmapped; i++) {
        int n = blocks_used();
        uint addr = bmap(&ino, mapped_bn[i]);
        finish();
        want(addr == mapped_addr[i] && blocks_used() == n,
             "%s: block %u mapped before is lost: rule 1 changes only its own entry", now, mapped_bn[i]);
    }
}

// block bn must be found through this slot and these two entries
static void at(uint bn, int slot, int first, int second, int new_blocks)
{
    char text[60];
    sprintf(text, "bn = %u", bn);
    now = text;
    int n = blocks_used();
    struct inode old = ino;
    uint addr = bmap(&ino, bn);
    finish();
    for (int i = 0; i < NDIRECT + 3; i++)
        want(i == slot || ino.addrs[i] == old.addrs[i], "%s: want slot %d of ip->addrs, not slot %d", now, slot, i);
    want(addr != 0, "%s: bmap returns 0, but the disk has room", now);
    want(ino.addrs[slot], "%s: ip->addrs[%d] must keep the first index block", now, slot);
    want(entry(ino.addrs[slot], first), "%s: entry %d of the first index block is still 0", now, first);
    want(entry(entry(ino.addrs[slot], first), second),
         "%s: entry %d of the second index block is still 0", now, second);
    want(entry(entry(ino.addrs[slot], first), second) == addr, "%s: return the data block", now);
    want(blocks_used() == n + new_blocks, "%s: %d new block(s) are needed, not %d", now, new_blocks, blocks_used() - n);
    want(bmap(&ino, bn) == addr && blocks_used() == n + new_blocks,
         "%s, a second time: it must find the same block and allocate nothing", now);
    finish();
    mapped_bn[nmapped] = bn;
    mapped_addr[nmapped++] = addr;
    still();
}

int main(void)
{
    fresh();
    memset(&ino, 0, sizeof ino);
    ino.dev = 1;
    at(266, 11, 0, 0, 3);
    at(267, 11, 0, 1, 1);
    now = "bn = 268, the disk is full";
    uint root = ino.addrs[11];
    balloc_fails = ballocs + 1;
    want(bmap(&ino, 268) == 0, "%s: return 0 (rule 4)", now);
    finish();
    balloc_fails = 0;
    want(ino.addrs[11] == root, "%s: slot 11 changed: rule 4 returns 0 and changes nothing", now);
    still();
    at(266 + 256, 11, 1, 0, 2);
    at(266 + 65535, 11, 255, 255, 2);
    at(266 + 65536, 12, 0, 0, 3);
    at(70000, 12, 16, 102, 2);
    at(131337, 12, 255, 255, 2);
    now = "bn = 9";
    uint d = bmap(&ino, 9);
    finish();
    want(d != 0 && d == ino.addrs[9], "%s: the given direct case must stay: slot 9", now);
    now = "bn = 265";
    uint s = bmap(&ino, 265);
    finish();
    want(s != 0 && s == entry(ino.addrs[10], 255), "%s: the given single case must stay: entry 255 of slot 10", now);
    still();

    for (int k = 1; k <= 3; k++) {
        char text[60];
        sprintf(text, "bn = 266, balloc number %d of 3 returns 0", k);
        now = text;
        fresh();
        memset(&ino, 0, sizeof ino);
        ino.dev = 1;
        balloc_fails = k;
        uint addr = bmap(&ino, 266);
        finish();
        want(addr == 0, "%s: return 0", now);
        want(ballocs == k, "%s: stop there", now);
    }
    return 0;
}
