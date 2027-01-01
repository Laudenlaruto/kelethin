// Small accessors of srs/VICSFFile.
#include "vicsffile.h"

VICSFFile::VICSFFile()
{
    callback = 0;
    context = 0;
}

void VICSFFile::SetProgressCallback(void (*newCallback)(void *), void *newContext)
{
    callback = newCallback;
    context = newContext;
}
