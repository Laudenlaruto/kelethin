// srs/VIScene: the queued shadows.
#include "viscene.h"

int VIScene::RenderShadows()
{
    for (int i = 0; i < numShadowed; i++)
        RenderShadow(shadowed[i]);
    return 0;
}
