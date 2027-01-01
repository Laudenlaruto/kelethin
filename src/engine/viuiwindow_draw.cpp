// VIUIWindow::Draw: the frame, the background and the title.
#include "viuiwindow.h"

extern "C" void *memset(void *to, int value, __SIZE_TYPE__ size);

int VIUIWindow::Draw()
{
    VIVect2I corner;
    VIVect2I whole;
    VIVect2I center;
    VIUIFrameParam frames[4];

    memset(frames, 0, sizeof(frames));
    frames[0].bottom.texture = (VIUITexId)0x25;
    frames[0].bottom.flags = 0;
    frames[0].left.texture = (VIUITexId)0x2A;
    frames[0].leftBottom.texture = (VIUITexId)0x24;
    frames[0].rightBottom.texture = (VIUITexId)0x24;
    frames[0].rightBottom.flags = 1;
    frames[0].right.texture = (VIUITexId)0x2A;
    frames[0].right.flags = 1;
    frames[0].leftTop.texture = (VIUITexId)0x24;
    frames[0].top.texture = (VIUITexId)0x25;
    frames[0].rightTop.texture = (VIUITexId)0x24;
    frames[0].rightTop.flags = 1;
    frames[1].leftTop.texture = (VIUITexId)0x2C;
    frames[1].leftTop.flags = 0;
    frames[1].top.texture = (VIUITexId)0x2D;
    frames[1].top.flags = 0;
    frames[1].rightTop.texture = (VIUITexId)0x2E;
    frames[1].rightTop.flags = 0;
    frames[1].right.texture = (VIUITexId)0x34;
    frames[1].right.flags = 0;
    frames[1].rightBottom.texture = (VIUITexId)0x32;
    frames[1].rightBottom.flags = 0;
    frames[1].bottom.texture = (VIUITexId)0x31;
    frames[1].bottom.flags = 0;
    frames[1].leftBottom.texture = (VIUITexId)0x30;
    frames[1].leftBottom.flags = 0;
    frames[1].left.texture = (VIUITexId)0x2F;
    frames[1].left.flags = 0;
    frames[2].bottom.texture = (VIUITexId)0x29;
    frames[2].left.texture = (VIUITexId)0x2B;
    frames[2].right.texture = (VIUITexId)0x2B;
    frames[2].right.flags = 1;
    frames[2].top.texture = (VIUITexId)0x26;
    frames[3].bottom.texture = (VIUITexId)0x66;
    frames[3].bottom.flags = 2;
    frames[3].left.texture = (VIUITexId)0x68;
    frames[3].leftBottom.texture = (VIUITexId)0x69;
    frames[3].rightBottom.texture = (VIUITexId)0x6A;
    frames[3].right.texture = (VIUITexId)0x68;
    frames[3].right.flags = 1;
    frames[3].top.texture = (VIUITexId)0x66;
    frames[3].leftTop.texture = (VIUITexId)0x65;
    frames[3].rightTop.texture = (VIUITexId)0x67;
    if (openDirection > 0.0f)
        openAmount = openAmount + 0.15f < 1.0f ? openAmount + 0.15f : 1.0f;
    else
        openAmount = openAmount - 0.2f > 0.0f ? openAmount - 0.2f : 0.0f;
    corner.x = middle.x - (size.x >> 1);
    corner.y = middle.y - (size.y >> 1);
    center.x = middle.x;
    center.y = middle.y;
    whole.x = size.x;
    whole.y = size.y;
    VIVect2I at;
    VIVect2I inside;
    float alpha = 1.0f - openAmount;
    alpha = 1.0f - alpha * alpha;
    at = corner;
    inside = whole;
    at.x += 10;
    at.y += 10;
    inside.x -= 20;
    inside.y -= 20;
    switch (frame) {
    case 0:
        ui->BlitFillFrame(at, VIVect2I(inside.x + 1, inside.y), frames[1], (VIUITexId)0x23, VIALPHABLEND_3, alpha, 1);
        ui->BlitFrame(corner, whole, frames[0], VIALPHABLEND_3, alpha, 1);
        break;
    case 1:
        ui->BlitFillFrame(at, inside, frames[3], (VIUITexId)0x3D, VIALPHABLEND_3, alpha * 0.75f, 1);
        break;
    case 2:
        ui->BlitRect((VIUITexId)0x33, at, VIVect2I(inside.x + 1, inside.y), VIALPHABLEND_3, alpha);
        ui->BlitFrame(corner, whole, frames[0], VIALPHABLEND_3, alpha, 1);
        break;
    }
    if (title[0]) {
        int width = ui->TextWidth(title) + 50;
        ui->BlitBar(title, VIColor32F(1.0f, 1.0f, 1.0f, alpha), VIVect2I(center.x - (width >> 1), at.y - 21), (VIUITexId)0x21,
                    (VIUITexId)0x22, width, VIALPHABLEND_3, alpha, 3, 1);
    }
    if (openAmount == 1.0f || openAmount == 0.0f)
        return 1;
    return 0;
}
