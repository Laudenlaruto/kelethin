// Small members of srs/VIUIWindow.
#include "viuiwindow.h"
#include "vitimer.h"

extern unsigned short sConvert16[];

void VIUIWindow::Free()
{
    state = 0;
}

VIUIWindow::~VIUIWindow()
{
}

const unsigned short *VIUIWindow::T(const char *text)
{
    VIString::str8to16(sConvert16, 0x800, text);
    return sConvert16;
}

const unsigned short *VIUIWindow::T(const unsigned short *text)
{
    return text;
}

const unsigned short *VIUIWindow::T(unsigned short row)
{
    return ui->GetString(row);
}

void VIUIWindow::ResetTickPulse()
{
    tickStart = VITimer::GetTime();
}

int VIUIWindow::IsOpening() const
{
    int result = 0;
    if (openAmount < 1.0f)
        result = openDirection == 1.0f;
    return result;
}

int VIUIWindow::IsOpen() const
{
    return openAmount == 1.0f;
}

void VIUIWindow::Open(bool now)
{
    if (now)
        openAmount = 1.0f;
    openDirection = 1.0f;
}

int VIUIWindow::IsClosing() const
{
    int result = 0;
    if (openAmount > 0.0f)
        result = openDirection == -1.0f;
    return result;
}

int VIUIWindow::IsClosed() const
{
    return openAmount == 0.0f;
}

void VIUIWindow::Close(bool now)
{
    if (now)
        openAmount = 0.0f;
    openDirection = -1.0f;
}

int VIUIWindow::TextBox(const unsigned short *text, int column, int row, int width, int rows, VIUICOLOR color, unsigned int flags)
{
    return TextBox(text, column, row, width, rows, colors[color], flags);
}

int VIUIWindow::CountLines(const unsigned short *text, int width)
{
    return TextBox(text, 0, 0, width, 0x100, VIUICOLOR_NORMAL, -1);
}
