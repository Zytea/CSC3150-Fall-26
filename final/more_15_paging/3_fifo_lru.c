/*
 * 15.3  page replacement with FIFO and LRU  (Lec 18)
 *
 * Return 1 for a hit, 0 for a page fault.
 * fifo_use(page): the program uses page.
 *   - FIFO: the victim is the frame loaded first
 *   - hand is the frame to load next
 * lru_use(page): the program uses page.
 *   - LRU: the victim is the frame used least recently
 *   - now counts the accesses of lru_use: 1, 2, 3, ...
 *   - time is a frame's last use
 * Two frames equally good: the first one is the victim.
 * At the start every frame is free (page -1, use 0, time 0), hand = 0, now = 0.
 *
 * Solution: 3_fifo_lru_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 15.3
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

int fifo_use(int page)
{
    // TODO
    for (int i = 0; i < NFRAMES; i++) {
        if(frame[i].page == page)
            return 1;
    }
    frame[hand].page = page;
    hand = (hand + 1) % NFRAMES;
    return 0;
}

int lru_use(int page)
{
    // TODO
    now++;
    for (int i = 0; i < NFRAMES; i++) {
        if(frame[i].page == page) {
            frame[i].time = now;
            return 1;
        }
    }
    int best = 0;
    for (int i = 0; i < NFRAMES; i++) {
        if(best == -1 || frame[i].time < frame[best].time)
            best = i;
    }
    
    
    frame[best].page = page;
    frame[best].time = now;
    return 0;
}
