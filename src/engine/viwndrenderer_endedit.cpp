// VIWndGenericRenderer::EndEdit.
#include "viwndgenericrenderer.h"

extern "C" int printf(const char *, ...);

// Ends the editing and returns the text.
const unsigned short *VIWndGenericRenderer::EndEdit()
{
    if (!editOwner) {
        unsigned short empty[1];
        empty[0] = 0;
        printf("EndEdit() : not in edit mode!\n");
        return empty;
    }
    VIWndEdit *field = &edit;
    field->SetVisible(false);
    editOwner->RemoveChild(field);
    editOwner = 0;
    return field->GetText();
}
