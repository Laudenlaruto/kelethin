// VIUIWindow: the frames, the bars and the lines of text inside a window.
#include "viui.h"
#include "viuiwindow.h"

extern "C" void *memset(void *to, int value, __SIZE_TYPE__ size);

VIUITexture *GetUITexture(VIUITexId texture);

inline VIVect2I VIUIWindow::RowCenter(int row)
{
    VIVect2I at;
    int height = ui->font.GetHeight(ui->raster, ui->dictionary) - 4;
    at.x = middle.x;
    at.y = middle.y - (size.y >> 1);
    at.x -= 8;
    at.y += titleHeight + height * row + 5;
    return at;
}

void VIUIWindow::DrawFrame(int column, int row, int width, int rowCount, unsigned int flags)
{
    int height = RowHeight();
    VIVect2I at(Corner().x + column, RowCenter(row).y - 4);
    VIVect2I inner(width, rowCount * height);
    VIVect2I outerAt(at.x - 4, at.y - 3);
    VIVect2I outerSize(inner.x + 8, flags & 0x40 ? inner.y : inner.y + 4);
    VIUIFrameParam frame;
    memset(&frame, 0, sizeof(frame));
    GetUITexture((VIUITexId)101);
    GetUITexture((VIUITexId)106);
    frame.bottom.texture = (VIUITexId)102;
    frame.left.texture = (VIUITexId)104;
    frame.leftBottom.texture = (VIUITexId)105;
    frame.rightBottom.texture = (VIUITexId)106;
    frame.right.texture = (VIUITexId)104;
    frame.top.texture = (VIUITexId)102;
    frame.leftTop.texture = (VIUITexId)101;
    frame.rightTop.texture = (VIUITexId)103;
    ui->StretchBlitEx((VIUITexId)61, outerAt, outerSize, VIALPHABLEND_3, openAmount * 0.1f);
    ui->BlitFrame(outerAt, outerSize, frame, VIALPHABLEND_NONE, openAmount, 1);
    VIUITexture *arrow = GetUITexture((VIUITexId)128);
    if (flags & 0x20) {
        ui->BlitEx((VIUITexId)128, VIVect2I(outerAt.x - arrow->size.x - 3, outerAt.y + (outerSize.y >> 1) - (arrow->size.y >> 1)), VIALPHABLEND_3, TickPulse(), 0);
        ui->BlitEx((VIUITexId)128, VIVect2I(outerAt.x + outerSize.x + 3, outerAt.y + (outerSize.y >> 1) - (arrow->size.y >> 1)), VIALPHABLEND_3, TickPulse(), 1);
    }
}

void VIUIWindow::DrawFrameVScroll(int column, int row, int width, int rowCount, float amount)
{
    int height = RowHeight();
    VIVect2I at(Corner().x + column, RowCenter(row).y - 4);
    VIVect2I inner(width, rowCount * height);
    VIVect2I outerAt(at.x - 4, at.y - 3);
    VIVect2I outerSize(inner.x + 8, inner.y + 4);
    DrawFrame(column, row, width, rowCount, 0);
    if (amount >= 0.0f && amount <= 1.0f) {
        GetUITexture((VIUITexId)84);
        VIVect2I bar(outerAt.x + outerSize.x - 4, outerAt.y);
        DrawVScroll(bar, outerSize.y, amount, 0);
    }
}

void VIUIWindow::DrawHScroll(int column, int row, int width, float amount, unsigned int flags)
{
    VIVect2I at(Corner().x + column, RowCenter(row).y - 4);
    VIVect2I bar(width, 16);
    ui->BlitBar("", VIColor32F(0.0f, 0.0f, 0.0f, 0.0f), at, (VIUITexId)165, (VIUITexId)164, bar.x, VIALPHABLEND_3, openAmount, 0, 1);
    VIUITexture *knob = GetUITexture((VIUITexId)166);
    if (flags & 0x20) {
        VIUITexture *arrow = GetUITexture((VIUITexId)128);
        ui->BlitEx((VIUITexId)128, VIVect2I(at.x - arrow->size.x - 3, at.y - 3), VIALPHABLEND_3, TickPulse(), 0);
        ui->BlitEx((VIUITexId)128, VIVect2I(at.x + bar.x + 3, at.y - 3), VIALPHABLEND_3, TickPulse(), 1);
    }
    at.x += (int)(amount * (bar.x - knob->size.x));
    ui->BlitEx(knob->id, at, VIALPHABLEND_3, openAmount, 0);
}

void VIUIWindow::DrawProgress(int column, int row, int width, float progress)
{
    int height = RowHeight();
    VIVect2I at(Corner().x + column, RowCenter(row).y - 4);
    VIVect2I inner(width, height - 4);
    VIVect2I outerAt(at.x - 4, at.y - 3);
    VIVect2I outerSize(inner.x + 8, inner.y + 4);
    VIUIFrameParam frame;
    memset(&frame, 0, sizeof(frame));
    GetUITexture((VIUITexId)101);
    GetUITexture((VIUITexId)106);
    frame.bottom.texture = (VIUITexId)102;
    frame.left.texture = (VIUITexId)104;
    frame.leftBottom.texture = (VIUITexId)105;
    frame.rightBottom.texture = (VIUITexId)106;
    frame.right.texture = (VIUITexId)104;
    frame.top.texture = (VIUITexId)102;
    frame.leftTop.texture = (VIUITexId)101;
    frame.rightTop.texture = (VIUITexId)103;
    ui->StretchBlitEx((VIUITexId)61, outerAt, outerSize, VIALPHABLEND_3, openAmount * 0.1f);
    ui->BlitFrame(outerAt, outerSize, frame, VIALPHABLEND_NONE, openAmount, 1);
    inner.x = (int)(inner.x * progress);
    VIVect2I corners[2];
    corners[0] = at;
    corners[1] = at;
    corners[1] += inner;
    VIColor32F color(0.0f, 0.0f, 0.8f, 1.0f);
    ui->FillRectangle(corners, &color);
}

// The place and the faded color are worked out, but not used.
void VIUIWindow::Text(const unsigned short *text, int column, int row, const VIColor32F &color, unsigned int flags)
{
    VIVect2I at = RowCenter(row);
    VIColor32F faded = color;
    float amount = 1.0f - openAmount;
    amount = 1.0f - amount * amount;
    faded.a *= amount;
    at.x = column + (middle.x - (size.x >> 1));
    TextBox(text, column, row, 640, 1, color, flags);
}

void VIUIWindow::Text(const unsigned short *text, int column, int row, VIUICOLOR color, unsigned int flags)
{
    Text(text, column, row, (const VIColor32F &)colors[color], flags);
}
