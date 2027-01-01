// VIWndEula: SetText.
#include "viwndeula.h"

// Tabs become spaces.
void VIWndEula::SetText(const unsigned short *newText, int length)
{
    text = new unsigned short[length + 1];
    for (int i = 0; i < length; i++) {
        text[i] = newText[i];
        if (text[i] == '\t')
            text[i] = ' ';
    }
    text[length] = 0;
    changed = 1;
}
