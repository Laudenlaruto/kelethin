// srs/VIWndGenericRenderer.
#include "vistation.h"

void VIWndGenericRenderer::Finish()
{
    VIStation *station = (VIStation *)GetAppPtr();
    if (station) {
        station->End();
        returnCode = 1;
    }
}
