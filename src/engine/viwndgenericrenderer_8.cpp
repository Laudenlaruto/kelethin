// srs/VIWndGenericRenderer.
#include "viwndgenericrenderer.h"

class VIGUIPage;

void VIWndGenericRenderer::AddPage(VIGUIPage *page)
{
    if (page) {
        pages.Insert(page, pages.Begin());
        this->page = page;
    }
}
