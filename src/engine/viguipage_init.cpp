// VIGUIPage::Init.
#define VIGUIPAGE_INLINE
#include "viguipage.h"

void VIGUIPage::Init(VIWndGenericRenderer *newRenderer, int width, int height)
{
    renderer = newRenderer;
    grid.Init(width, height);
}
