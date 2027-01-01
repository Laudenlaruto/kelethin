// srs/VIWndEdit.
#include "viwndedit.h"

bool VIWndEdit::Next()
{
    ResetBlink();
    return SetCaretOffset(CaretOffset() + 1);
}

bool VIWndEdit::Prev()
{
    ResetBlink();
    return SetCaretOffset(CaretOffset() - 1);
}
