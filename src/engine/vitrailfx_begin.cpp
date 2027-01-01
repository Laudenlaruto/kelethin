// VITrailFxBegin.
#include "vilist.h"
#include "vitrailfx.h"

extern VILList sFreeTrailFx[];
extern VILList sActiveTrailFx[];

VITrailFx *VITrailFxBegin(long a, int b, float c)
{
    VITrailFx *fx = (VITrailFx *)sFreeTrailFx->RemHead();
    if (fx) {
        fx->Init(a, b, c);
        sActiveTrailFx->AddTail(fx);
    }
    return fx;
}
