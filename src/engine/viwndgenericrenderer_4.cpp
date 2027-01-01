// srs/VIWndGenericRenderer.
#include "viwndgenericrenderer.h"

void VIWndGenericRenderer::PopDialog()
{
    if (dialog)
        dialog->Hide();
}

void VIWndGenericRenderer::ResetTick()
{
    tickStart = VITimer::GetTime();
}
