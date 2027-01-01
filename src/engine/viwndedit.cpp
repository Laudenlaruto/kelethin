// Small accessors of srs/VIWndEdit.
#pragma implementation "viwndedit.h"
#include "viwndedit.h"
#include "vistring.h"

void VIWndEdit::SetDisplayRows(int a0)
{
    displayRows = a0;
}

int VIWndEdit::IsCrEnabled()
{
    return multiline;
}

void VIWndEdit::EnableSp(int a0)
{
    spaces = a0;
}

int VIWndEdit::IsSpEnabled()
{
    return spaces;
}

int VIWndEdit::CaretOffset()
{
    return caret;
}

void VIWndEdit::SetText(const unsigned short *a0)
{
    VIString::strcpy16(text, maxLength * 2, a0);
    SetCaretOffset(VIString::strlen16(text));
}

void VIWndEdit::SetText(const char *a0)
{
    VIString::str8to16(text, maxLength * 2, a0);
    SetCaretOffset(VIString::strlen16(text));
}

void VIWndEdit::ClearText()
{
    *text = 0;
    SetCaretOffset(0);
}
