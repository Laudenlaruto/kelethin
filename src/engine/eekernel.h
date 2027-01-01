// The parameters of the threads and semaphores of the console's kernel (eekernel.h of Sony's library).
#ifndef EEKERNEL_H
#define EEKERNEL_H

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
    int waitType;               // 0x24: this and the others are only answers of ReferThreadStatus()
    int waitId;                 // 0x28
    int wakeupCount;            // 0x2C
};

#endif
