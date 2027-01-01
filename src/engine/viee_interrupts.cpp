// The EE's own instructions, which C++ has no words for: waiting for a DMA channel, and leaving an interrupt.
// Retail has them at 0x010F9B64 to 0x010F9B84 (VIEEDMASync), 0x010F9BBC to 0x010F9BD4 (VIEEDMAIsBusy), and `sync; ei` at
// 0x010CB570 (VIEEFileDelayTh), 0x011345E0 (VITimer::Handler), 0x01114B8C (VIEERasterDMACHandler) and 0x01150BA0 (sAlarmCallback).
#include "../ptrint.h"
#include "vitimer.h"

struct sceDmaChan;

extern "C" {
sceDmaChan *sceDmaGetChan(int channel);
int sceDmaSync(sceDmaChan *channel, int mode, int timeout);
int iSignalSema(int semaphore);
int iWakeupThread(int thread);
}

// PC64: a register of the PS2's timer
#define T0_MODE ((volatile unsigned int *)0x10000010)

static inline void exitHandler()
{
#ifndef FAYDARK_PC
    asm volatile("sync\n\tei");
#endif
    // PC64: does nothing, there is no interrupt to leave
}

// Until the channel that D_PCR names is done.
static inline void waitForChannel()
{
#ifndef FAYDARK_PC
    asm volatile(".set noreorder\n\tsync\n1:\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tbc0f 1b\n\tnop\n\tnop\n\t.set reorder");
#endif
    // PC64: does not wait, there is no DMA channel
}


void VIEEDMASync(int channel)
{
    static int First = 1;
    if (channel == 1) {
        if (!First)
            waitForChannel();
        First = 0;
    } else {
        sceDmaSync(sceDmaGetChan(channel), 0, 0);
    }
}

// 1 while the channel that D_PCR names is busy. Its li, addi and sw are the original's own assembly too: the compiler never writes
// `addi`, it would not take $7 with $2 free, and retail's symbol table has the block's label (dmaBusy, 0x010f9bd4).
static inline int channelIsBusy()
{
#ifdef FAYDARK_PC
    return 0;                   // PC64: there is no DMA channel, so it is never busy
#else
    int busy;
    asm volatile(".set noreorder\n\tli $7, 1\n\tsync\n\tbc0f 1f\n\tnop\n\tnop\n\taddi $7, $7, -1\n1:\tsw $7, %0\n\t.set reorder" : "=m"(busy) : : "$7");
    return busy;
#endif
}

int VIEEDMAIsBusy()
{
    return channelIsBusy();
}

void VIEEFileDelayTh(int id, unsigned short time, void *semaphore)
{
    iSignalSema((int)(ptrint)semaphore);
    exitHandler();
}

void VIEEDMASend(int channel, void *data);
extern void *pVIEERasterPendingDMA;

int VIEERasterDMACHandler(int channel)
{
    if (channel == 1) {
        if (pVIEERasterPendingDMA)
            VIEEDMASend(channel, pVIEERasterPendingDMA);
        pVIEERasterPendingDMA = 0;
    }
    exitHandler();
    return 0;
}

int VITimer::Handler(int cause)
{
    SystemTime += 2;
    *T0_MODE = TimerMode;
    exitHandler();
    return 0;
}

void sAlarmCallback(int id, unsigned short time, void *thread)
{
    iWakeupThread((int)(ptrint)thread);
    exitHandler();
}
