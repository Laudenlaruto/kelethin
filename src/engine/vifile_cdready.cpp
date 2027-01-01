// VIFile CD drive readiness.
#include "vifile.h"

extern "C" int sceCdDiskReady(int mode);

int VIFile::CDDiskReady(int mode)
{
    if (!sIopStream) {
        return sceCdDiskReady(mode);
    }
    return 2;
}
