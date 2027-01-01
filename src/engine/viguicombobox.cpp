// Small accessors of srs/VIGUIComboBox.
#include "viguicombobox.h"

extern "C" void free(void *);
extern "C" char *__wrap_strdup(const char *);

int VIGUIComboBox::OnKeyUp(int a0)
{
    return 0;
}

void VIGUIComboBox::SetPopupSize(int a0, int a1)
{
    popupWidth = a0;
    popupHeight = a1;
}

void VIGUIComboBox::SetAction(const char *a0)
{
    if (action)
        free(action);
    if (a0)
        action = __wrap_strdup(a0);
    else
        action = 0;
}
