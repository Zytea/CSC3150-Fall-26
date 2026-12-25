/* 15.3 solution: page replacement with FIFO and LRU */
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
    for (int i = 0; i < NFRAMES; i++) {
        if (frame[i].page == page)
            return 1;             // hit: hand stays put
    }

    frame[hand].page = page;      // free or loaded first
    hand = (hand + 1) % NFRAMES;  // wrap
    return 0;                     // fault
}

int lru_use(int page)
{
    int best;

    now++;             // hits count too
    for (int i = 0; i < NFRAMES; i++) {
        if (frame[i].page == page) {
            frame[i].time = now;
            return 1;  // hit
        }
    }

    best = -1;         // not found
    for (int i = 0; i < NFRAMES; i++) {
        if (best == -1 || frame[i].time < frame[best].time)  // first wins ties
            best = i;
    }

    frame[best].page = page;
    frame[best].time = now;
    return 0;          // fault
}
