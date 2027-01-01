// VIGUIDialog destructor and Init.
#pragma implementation "viguidialog.h"
#include "vistation.h"

extern "C" void *memset(void *s, int c, __SIZE_TYPE__ n);

VIGUIDialog::~VIGUIDialog()
{
    window.Free();
    memset(text, 0, sizeof(text));
}

void VIGUIDialog::Init(VIWndGenericRenderer *renderer, int width, int height)
{
    VIGUIPage::Init(renderer, width, height);
    memset(text, 0, sizeof(text));
    VIStation *station = (VIStation *)this->renderer->GetAppPtr();
    if (station) {
        lines = 0;
        scroll = 0;
        unknownDFC = 0;
        question = 0;
        window.Init(&station->ui, VIVect2I(0, 0), VIVect2I(320, 200), 0x190, 0xB, 0);
    }
}
