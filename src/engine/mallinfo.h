// What newlib's mallinfo() says about the memory of malloc().
#ifndef MALLINFO_H
#define MALLINFO_H

struct mallinfo {
    int arena;                  // 0x00: all that malloc has from the system
    int ordblks;
    int smblks;
    int hblks;
    int hblkhd;
    int usmblks;
    int fsmblks;
    int uordblks;               // 0x1C: in use
    int fordblks;               // 0x20: free
    int keepcost;
};

extern "C" struct mallinfo mallinfo();

#endif
