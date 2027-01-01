// VIGUIComboBox: looking up the choice that is shown, and its keys.
#include "viwndgenericrenderer.h"
#include "viguicombobox.h"

extern "C" {
int sprintf(char *text, const char *format, ...);
int strcmp(const char *a, const char *b);
}

enum { KEY_SELECT = 134, KEY_CANCEL = 135, KEY_UP = 138, KEY_DOWN = 139 };

// Retail has these two after the others, where the compiler puts inline functions.
inline void VIGUIComboBox::ModifySelection(int by)
{
    int wanted = selection + by;
    int first = top;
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

inline void VIGUIComboBox::SetValue(int index)
{
    VIGUIStringDataModel *strings = GetStringDataModel();
    if (strings) {
        int n = 0;
        for (ptrint i = options.Begin(); i != options.End(); i = options.Next(i)) {
            if (n == index) {
                char *text = options[i];
                if (text) {
                    selection = n;
                    strings->SetString(text);
                }
                return;
            }
            n++;
        }
    }
}

void VIGUIComboBox::UpdateSelectedIndex()
{
    VIGUIStringDataModel *strings = GetStringDataModel();
    if (strings) {
        char *shown = strings->GetString();
        if (shown) {
            int n = 0;
            for (ptrint i = options.Begin(); i != options.End(); i = options.Next(i)) {
                char *text = options[i];
                if (text && !strcmp(text, shown)) {
                    selection = n;
                    ModifySelection(0);
                    return;
                }
                n++;
            }
        }
    }
}

int VIGUIComboBox::OnKeyDown(int key)
{
    if (!renderer)
        return 0;
    if (hideChoice) {
        if (key == KEY_UP) {
            ModifySelection(-1);
            return 1;
        }
        if (key == KEY_DOWN) {
            ModifySelection(1);
            return 1;
        }
        if (key == KEY_SELECT) {
            SetValue(selection);
            renderer->ActionOccured(action);
            return 1;
        }
        return 0;
    }
    if (open) {
        if (key == KEY_UP)
            ModifySelection(-1);
        else if (key == KEY_DOWN)
            ModifySelection(1);
        else if (key == KEY_SELECT) {
            SetValue(selection);
            open = 0;
        } else if (key == KEY_CANCEL)
            open = 0;
        return 1;
    }
    if (key == KEY_SELECT) {
        UpdateSelectedIndex();
        open ^= 1;
    }
    return open;
}
