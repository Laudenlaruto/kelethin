// VIWndEdit: where the caret is.
#include "viwndedit.h"
#include "vistring.h"

bool VIWndEdit::SetCaretOffset(int offset)
{
    int length = text ? VIString::strlen16(text) : 0;
    int wanted = offset < length ? offset : length;
    wanted = wanted < 0 ? 0 : wanted;
    selection = -1;
    bool changed = wanted != caret;
    caret = wanted;
    return changed;
}

int VIWndEdit::GetCaretPos(VIVect2I *position)
{
    int start = 0;
    for (int i = 0; i < lineCount; i++) {
        int length = lines[i].length;
        if (caret <= start + length) {
            if (lines[i].newline && caret - start == length) {
                position->x = 0;
                position->y = i + 1;
            } else {
                position->x = caret - start;
                position->y = i;
            }
            return 0;
        }
        start += length;
    }
    return -1;
}
