// The queue of memory card commands (unit main/MCA_Process).
#ifndef MCACMD_H
#define MCACMD_H

#include "../ptrint.h"

struct queueCmd {
    int cmd;
    ptrint a;           // a number, or the address of a name or a buffer
    int b;
    ptrint c;
};

extern queueCmd commandQueue[256];
extern int queueEnd;
extern int queueStart;

#endif
