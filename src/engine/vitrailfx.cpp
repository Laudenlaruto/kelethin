// srs/VITrailFx.
#include "vilist.h"
#include "vitrailfx.h"

extern VILList sInactiveTrailFx;

void VITrailFxEnd(VITrailFx *fx)
{
    fx->Remove();
    sInactiveTrailFx.AddTail(fx);
}
