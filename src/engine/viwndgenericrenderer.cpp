// Small accessors of srs/VIWndGenericRenderer.
#include "viwndgenericrenderer.h"

int VIWndGenericRenderer::Init()
{
    return 0;
}

VIWndEdit *VIWndGenericRenderer::WndEdit()
{
    return &edit;
}

int VIWndGenericRenderer::IsInEdit()
{
    return editOwner != 0;
}
