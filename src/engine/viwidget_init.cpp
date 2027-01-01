// VIWidget: buttons, checkboxes, and the text of an input field.
#define VIWIDGET_OPTIONS
#include "viwidget.h"
#include "vistring.h"

int VIWidget::InitButton(const unsigned short *text, VIVect2I at, int newWidth, unsigned int id)
{
    type = WIDGET_BUTTON;
    VIString::strcpy16(label, 64, text);
    location = at;
    flags = id;
    width = newWidth;
    glow = 0;
    return 0;
}

int VIWidget::InitCheckbox(const unsigned short *text, int newLabelEnd, VIVect2I at)
{
    type = WIDGET_CHECKBOX;
    VIString::strcpy16(label, 64, text);
    location = at;
    labelEnd = newLabelEnd;
    width = 0;
    glow = 0;
    flags = 0;
    return 0;
}

int VIWidget::InitEdit(const unsigned short *text, int newLabelEnd, VIVect2I at, int newWidth, unsigned int id)
{
    unsigned short empty[1];
    type = WIDGET_EDIT;
    VIString::strcpy16(label, 64, text);
    location = at;
    labelEnd = newLabelEnd;
    width = newWidth;
    flags = id;
    glow = 0;
    empty[0] = 0;
    SetValue(empty);
    return 0;
}

int VIWidget::InitCombo(const unsigned short *text, int newLabelEnd, VIVect2I at, int newWidth, const unsigned short **newOptions, int newCount, int newSelected)
{
    type = WIDGET_COMBO;
    VIString::strcpy16(label, 64, text);
    flags = 0;
    location = at;
    options = newOptions;
    labelEnd = newLabelEnd;
    width = newWidth;
    state = newSelected;
    count = newCount;
    rows = newCount < 4 ? newCount : 3;
    glow = 0;
    selection = 0;
    top = 0;
    return 0;
}

int VIWidget::InitCombo(const unsigned short *text, int newLabelEnd, VIVect2I at, int newWidth, int newFirst, int last, int newSelected)
{
    type = WIDGET_COMBO;
    VIString::strcpy16(label, 64, text);
    flags = 2;
    location = at;
#ifndef FAYDARK_PC
    options = (const unsigned short **)newFirst;
#else
    first = newFirst;
#endif
    labelEnd = newLabelEnd;
    width = newWidth;
    state = newSelected;
    count = last - newFirst + 1;
    rows = count < 4 ? count : 3;
    glow = 0;
    selection = 0;
    top = 0;
    return 0;
}

void VIWidget::SetValue(const unsigned short *text)
{
    if (text) {
        if (value)
            delete[] value;
        value = new unsigned short[VIString::strlen16(text) + 1];
        int size = VIString::strlen16(text) + 1;
        VIString::strcpy16(value, size * 2, text);
    }
}
