// srs/VIRadialFloraSystem.
#include "viradialflora.h"

int VIRadialFloraSystem::QSortCompare(const void *a, const void *b)
{
    float fa = *(const float *)a;
    float fb = *(const float *)b;
    if (fa < fb)
        return -1;
    if (fa == fb)
        return 0;
    return 1;
}
