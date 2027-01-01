// VIUIWindow: where a row is, and the arrows beside it.
#define VIVECT2I_COPY_SET
#include "viuiwindow.h"

VIVect2I VIUIWindow::RowCenter(int row)
{
    VIVect2I at;
    int rowHeight = RowHeight();
    at.x = middle.x;
    at.y = middle.y - (size.y >> 1);
    at.x -= 8;
    at.y += titleHeight + rowHeight * row + 5;
    return at;
}

int VIUIWindow::TickR(int column, int row, bool pulse)
{
    VIVect2I at = RowCenter(row);
    at.x = middle.x - (size.x >> 1) + column - 16;
    at.y -= 5;
    return ui->BlitEx(VIUITEX_TICKR, at, (VIAlphaBlendMode)3, pulse ? TickPulse() : 1.0f, 0);
}

int VIUIWindow::TickU(int column, int row, bool pulse)
{
    VIVect2I at = RowCenter(row);
    at.x = middle.x - (size.x >> 1) + column - 8;
    at.y -= 5;
    return ui->BlitEx(VIUITEX_TICKU, at, (VIAlphaBlendMode)3, pulse ? TickPulse() : 1.0f, 0);
}

int VIUIWindow::TickD(int column, int row, bool pulse)
{
    VIVect2I at = RowCenter(row);
    at.x = middle.x - (size.x >> 1) + column - 8;
    at.y -= 5;
    return ui->BlitEx(VIUITEX_TICKD, at, (VIAlphaBlendMode)3, pulse ? TickPulse() : 1.0f, 0);
}
