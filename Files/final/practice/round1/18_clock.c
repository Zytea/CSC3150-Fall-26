/*
 * Question 18: page replacement with Clock       (Lec 18)
 *
 * The frames form a circle. hand is the frame to check next.
 * A use bit is 1 when the page was used since the hand passed it.
 *
 * On a page fault the hand looks for a frame with use bit 0.
 * A frame with use bit 1 gets a second chance: the bit becomes 0, the
 * hand goes on. After the load the hand moves one more frame.
 * A hit does not move the hand.
 */
#define NFRAMES 3

struct frame {
    int page;     // the page in this frame, -1: empty
    int use;      // the use bit, 0 for an empty frame
};

struct frame frame[NFRAMES];
int hand;

// the program uses page. Return 1 for a hit, 0 for a page fault
int use_page(int page)
{
    // 1. the page is in a frame: its use bit becomes 1, return 1
    for (int i = 0; i < NFRAMES; i++) {
        if (____) {
            ____;
            return 1;
        }
    }

    // 2. page fault: while the use bit at the hand is 1, make it 0 and
    //    move the hand one frame, around the circle
    while (____) {
        ____;
        ____;
    }

    // 3. load the page into the frame at the hand, with use bit 1
    ____;
    ____;

    // 4. move the hand one frame, return 0
    hand = ____;
    return 0;
}

// the number of page faults for pages[0..n-1]
int count_faults(const int *pages, int n)
{
    int faults = 0;

    // 1. use every page, count the faults, return the count
    for (int i = 0; i < n; i++)
        if (____)
            faults++;
    return faults;
}
