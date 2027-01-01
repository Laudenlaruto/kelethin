// VIGUIComboBox: ModifySelection, UpdateSelectedIndex.
#include "viwndgenericrenderer.h"
#include "viguicombobox.h"

extern "C" {
int sprintf(char *text, const char *format, ...);
int strcmp(const char *a, const char *b);
}

void VIGUIComboBox::ModifySelection(int by)
{
    int first = top;
    int wanted = selection + by;
    int bottom = first + rows - 1;
    if (wanted >= 0 && wanted < options.Size()) {
        selection += by;
        if (selection < first)
            top -= first - selection;
        else if (bottom < selection)
            top += selection - bottom;
    }
    char text[256];
    sprintf(text, "ModifyComboSelection:%s", name);
    renderer->ActionOccured(text);
}

// Selects the option that the model names.
void VIGUIComboBox::UpdateSelectedIndex()
{
    VIGUIStringDataModel *model = GetStringDataModel();
    if (!model)
        return;
    char *text = model->GetString();
    if (!text)
        return;
    int index = 0;
    for (ptrint i = options.Begin(); i != options.End(); i = options.Next(i), index++) {
        char *item = options[i];
        if (item && strcmp(item, text) == 0) {
            selection = index;
            ModifySelection(0);
            return;
        }
    }
}
