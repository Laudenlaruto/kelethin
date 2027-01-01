// srs/VIWndGenericRenderer.
#include "viwndgenericrenderer.h"

int VIWndGenericRenderer::InitDone()
{
    if (!ready)
        PostInit();
    return ready;
}
