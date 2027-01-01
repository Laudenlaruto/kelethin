// Small accessors of srs/VIESFParse.
#include "viesfparse.h"

VIESFParse::~VIESFParse()
{
}

int VIESFParse::SetPermResource(int a0)
{
    hold = a0;
    return 0;
}

void VIESFParse::SetProgressCallback(void (*a0)(void *), void *a1)
{
    progress = a0;
    progressData = a1;
}
