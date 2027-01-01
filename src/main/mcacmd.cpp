// MCA_Cmd (main/MCA_Process), apart from the headers.
#include "mcacmd.h"

// Queues a memory card command; when the queue wraps onto its start, waits a little.
void MCA_Cmd(int cmd, ptrint a, int b, ptrint c)
{
    commandQueue[queueEnd].cmd = cmd;
    commandQueue[queueEnd].a = a;
    commandQueue[queueEnd].b = b;
    commandQueue[queueEnd].c = c;
    queueEnd++;
    if (queueEnd == 256)
        queueEnd = 0;
    if (queueEnd == queueStart) {
        for (int i = 0; i < 256; i++)
            ;
    }
}
