// srs/VIGUIComboBox: adding an option.
#include "viguicombobox.h"

extern "C" char *__wrap_strdup(const char *s);

void VIGUIComboBox::AddOption(char *name)
{
    if (name) {
        char *copy = __wrap_strdup(name);
        if (copy)
            options.Add(copy);
        if (hideChoice && options.Size() == 1)
            SetValue(0);
    }
}
