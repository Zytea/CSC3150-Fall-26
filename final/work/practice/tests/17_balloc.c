#define MINE_BALLOC
#include "answer.c"
#include "17_fs_disk.h"

static void all_used(void)
{
    for (uint b = 0; b < FSSIZE; b++)
        mark(b);
}

int main(void)
{
    fresh();
    now = "balloc on a fresh disk (blocks 0 to 5 in use)";
    memset(disk[6], 0xAB, BSIZE);
    int r = refs();
    uint b = balloc(ROOTDEV);
    clean(r);
    want(b == DATA0 + 1, "%s: want block 6, the first free one, got %u", now, b);
    want(bit(6), "%s: bit 6 of the bitmap must be 1 now", now);
    want(!bit(7), "%s: only bit 6 may change", now);
    for (int i = 0; i < BSIZE; i++)
        want(disk[6][i] == 0, "%s: the new block must be zeroed: bzero(dev, b + bi)", now);
    now = "balloc a second time";
    b = balloc(ROOTDEV);
    clean(r);
    want(b == 7, "%s: want block 7, got %u", now, b);

    now = "bfree(6)";
    bfree(ROOTDEV, 6);
    clean(r);
    want(!bit(6), "%s: bit 6 must be 0 now", now);
    want(bit(7) && bit(5), "%s: only bit 6 may change", now);
    now = "balloc after bfree(6)";
    want(balloc(ROOTDEV) == 6, "%s: block 6 is the first free one again", now);
    clean(r);

    now = "only block 13 is free";
    fresh();
    all_used();
    disk[sb.bmapstart][1] &= ~(1 << 5);
    b = balloc(ROOTDEV);
    want(b == 13, "%s: want 13 (byte 13 / 8 = 1, bit 13 %% 8 = 5), got %u", now, b);
    clean(1);
    now = "bfree(200)";
    bfree(ROOTDEV, 200);
    want(disk[sb.bmapstart][25] == 0xFE, "%s: byte 200 / 8 = 25 must lose bit 200 %% 8 = 0 only", now);
    clean(1);

    now = "bfree(BPB + 7): bit 7 of the second bitmap block";
    fresh();
    uchar *second = disk[sb.bmapstart + 1];     // BBLOCK(BPB + 7, sb)
    uchar keep0 = second[0], keep1 = disk[sb.bmapstart][0];
    second[0] |= 1 << 7;
    bfree(ROOTDEV, BPB + 7);
    want((second[0] & (1 << 7)) == 0, "%s: BBLOCK(b, sb), then bi = b %% BPB: bit 7 of byte 0 must be 0", now);
    want(disk[sb.bmapstart][0] == keep1, "%s: the first bitmap block must not change", now);
    second[0] = keep0;
    clean(1);

    now = "only block BPB + 3 is free: the second bitmap block";
    fresh();
    all_used();
    disk[sb.bmapstart + 1][0] &= ~(1 << 3);
    b = balloc(ROOTDEV);
    want(b == BPB + 3, "%s: bread(dev, BBLOCK(b, sb)) for each b: want %u, got %u", now, (uint)BPB + 3, b);
    clean(1);

    now = "the disk is full (bits past sb.size are 0)";
    fresh();
    all_used();
    want(balloc(ROOTDEV) == 0, "%s: return 0; a bit past sb.size is no block", now);
    clean(1);

    now = "bfree of a free block";
    fresh();
    catching = 1;
    if (setjmp(jb) == 0) {
        bfree(ROOTDEV, 100);
        fail("%s: panic(\"freeing free block\")", now);
    }
    want(strcmp(panicked, "freeing free block") == 0, "%s: panic(\"freeing free block\")", now);
    return 0;
}
