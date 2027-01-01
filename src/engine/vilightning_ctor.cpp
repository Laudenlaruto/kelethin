// VILightning: the constructor.
#define VIMATRIX44_CTOR
#include "vilightning.h"

VILightning::VILightning()
{
    start.Set(0.0f, 0.0f, 0.0f);
    end.Set(0.0f, 0.0f, 0.0f);
    trace = -1;
    time = 0;
    color.Set(1.0f, 1.0f, 1.0f, 1.0f);
    boltCount = 0;
    traceCount = 0;
    traceTime = 0;
    maxBranchCount = 0;
    charge = 0.0f;
    brightness = 0.0f;
}
