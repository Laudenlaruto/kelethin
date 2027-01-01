// Types of Sony's libraries (eekernel.h, libdma.h, libmc.h, libcdvd.h) and newlib's malloc.h, as far as the game uses them.
#ifndef SDK_H
#define SDK_H

struct SemaParam {
    int currentCount;           // 0x00
    int maxCount;               // 0x04
    int initCount;              // 0x08
    int numWaitThreads;         // 0x0C
    unsigned int attr;          // 0x10
    unsigned int option;        // 0x14
};

struct ThreadParam {
    int status;                 // 0x00
    void (*entry)(void *);      // 0x04
    void *stack;                // 0x08
    int stackSize;              // 0x0C
    void *gpReg;                // 0x10
    int initPriority;           // 0x14
    int currentPriority;        // 0x18
    unsigned int attr;          // 0x1C
    unsigned int option;        // 0x20
    int waitType;               // 0x24
    int waitId;                 // 0x28
    int wakeupCount;            // 0x2C
};

struct sceDmaChan {             // a DMA channel's registers
    unsigned int chcr;          // 0x00: channel control (bit 6 = TTE, tag transfer enable); the rest is the library's
};

struct sceMcStDateTime {
    unsigned char resv2;        // 0x00
    unsigned char sec, min, hour, day, month;   // plain numbers, not BCD
    unsigned short year;        // 0x06
};

struct sceMcTblGetDir {         // an entry of a memory card directory, 0x40 bytes per file
    sceMcStDateTime create;     // 0x00
    sceMcStDateTime modify;     // 0x08
    unsigned int fileSizeByte;  // 0x10
    unsigned short attrFile;    // 0x14
    unsigned short reserve1;
    unsigned int reserve2;
    unsigned int pdaAplNo;
    char name[0x20];            // 0x20: EntryName
};

struct sceCdCLOCK {             // the clock of the console; each field as two decimal digits (BCD)
    unsigned char stat, second, minute, hour, pad, day, month, year;
};

#ifdef __ANDROID__          // its library has one with other numbers
#define mallinfo ps2_mallinfo
#endif
struct mallinfo {
    int arena, ordblks, smblks, hblks, hblkhd, usmblks, fsmblks, uordblks, fordblks, keepcost;
};

#endif
