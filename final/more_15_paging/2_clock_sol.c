/* 15.2 solution: page replacement with Clock */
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
    for (int i = 0; i < NFRAMES; i++) {
        if (frame[i].page == page) {
            frame[i].use = 1;         // used since last sweep
            return 1;                 // hit: hand stays put
        }
    }

    while (frame[hand].use == 1) {    // second chance
        frame[hand].use = 0;          // clear for next sweep
        hand = (hand + 1) % NFRAMES;  // wrap
    }

    frame[hand].page = page;
    frame[hand].use = 1;              // used since last sweep
    hand = (hand + 1) % NFRAMES;      // wrap
    return 0;                         // fault
}

int count_faults(const int *pages, int n)
{
    int faults = 0;

    for (int i = 0; i < n; i++) {
        if (clock_use(pages[i]) == 0)  // fault
            faults++;
    }
    return faults;
}
