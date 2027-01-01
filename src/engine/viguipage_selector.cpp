// VIGUIPage::SetSelector.
#include "viguipage.h"

void VIGUIPage::SetSelector(VIGUIObject *object)
{
    selector = object;
    object->SetSelectEffect(SELECTEFFECT_SELECTOR);
    selector->SetAlphaFadeVal(0.05f);
}
