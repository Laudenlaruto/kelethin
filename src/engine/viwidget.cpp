// Small accessors of srs/VIWidget.

#include "viwidget.h"
#include "vistring.h"

VIWidget::~VIWidget()
{
}

void VIWidget::Reset()
{
    glow = 0;
}

int VIWidget::Type() const
{
    return type;
}

const unsigned short *VIWidget::Label() const
{
    return label;
}

const unsigned short *VIWidget::Value() const
{
    return value;
}

int VIWidget::State() const
{
    return state;
}

void VIWidget::SetState(int a0)
{
    state = a0;
}

int VIWidget::OptionCount() const
{
    return count;
}

int VIWidget::Selection() const
{
    return state;
}

void VIWidget::SetSelection(int a0)
{
    state = a0;
}

int VIWidget::ListSelection() const
{
    return selection;
}

int VIWidget::Error() const
{
    return error;
}

void VIWidget::SetError(int a0)
{
    error = a0;
}

VIWidget::VIWidget() : type(WIDGET_NONE)
{
    value = 0;
    state = 0;
    error = 0;
}

void VIWidget::SetLabel(const unsigned short *a0)
{
    VIString::strcpy16(label, 0x40, a0);
}

void VIWidget::SetListSelection(int a0)
{
    if (a0 < 0)
        a0 = 0;
    if (a0 >= count - 1)
        a0 = count - 1;
    selection = a0;
}

void VIWidget::Free()
{
    if (value)
        delete[] value;
    value = 0;
}
