/*
 * 15.2  page replacement with Clock            (Lec 18)
 *
 * NFRAMES frames form a ring.
 * hand is the frame to check next.
 * clock_use(page): the program uses page. Return 1 for a hit, 0 for a page fault.
 *   - hit: the use bit becomes 1, the hand does not move
 *   - fault: start from the hand:
 *       - a frame with use 1 gets use 0 and the hand moves on
 *       - the first frame with use 0 gets the page, with use 1
 *       - the hand moves one more
 * count_faults(pages, n): use pages[0..n-1] in order, return the number of faults.
 * At the start every frame is free (page -1, use 0, time 0), hand = 0.
 *
 * Solution: 2_clock_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 15.2
 */
#define NFRAMES 3

struct frame {
    int page;  // the page in this frame, -1: free
    int use;   // Clock: the use bit
    int time;  // LRU: when last used
};

struct frame frame[NFRAMES];
int hand;  // FIFO, Clock: the frame to check next
int now;   // LRU: the number of the access

int clock_use(int page)
{
    // TODO
}

int count_faults(const int *pages, int n)
{
    // TODO
}
