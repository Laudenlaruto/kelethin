// VIGUIComboBox: the constructor, and Clear.
#include "viguicombobox.h"

extern "C" void free(void *p);

class VIWndGenericRenderer;
class VIGUIDataStore;

VIGUIComboBox::VIGUIComboBox(const char *name, VIWndGenericRenderer *renderer, VIGUIDataStore *store, bool editable)
    : VIGUIText(name, GUITYPE_COMBOBOX, renderer, store)
{
    hideChoice = editable;
    rows = 1;
    popupWidth = -1;
    popupHeight = 75;
    action = 0;
    selection = 0;
    top = 0;
    open = editable;
}

void VIGUIComboBox::Clear()
{
    for (ptrint i = options.Begin(); i != options.End();) {
        char *item = options[i];
        ptrint next = options.Erase(i);
        if (item)
            free(item);
        i = next;
    }
    options.Clear();
    selection = -1;
}
