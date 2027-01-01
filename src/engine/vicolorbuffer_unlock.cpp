// VIColorBuffer: Unlock.

#include "viprimbuffer.h"

struct VIColor32;
struct _sceDmaTag;

int VIColorBuffer::Unlock()
{
    if (!locked)
        return -1;
    locked = 0;
    pBuildSource = 0;
    pBuildDMATag = 0;
    BuildVQSource = 0;
    BuildI = 0;
    BuildM = -1;
    BuildMLeft = 0;
    BuildP = -1;
    BuildPLeft = 0;
    return 0;
}
