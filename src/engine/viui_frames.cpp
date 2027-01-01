// VIUI: frames made of four corners and four edges, and the studs on their edges.
#include "viui.h"
#include "viuiwindow.h"

VIUITexture *GetUITexture(VIUITexId id);

// size is const: retail schedules its loads across the stores to the stack.
int VIUI::BlitFrame(VIVect2I at, const VIVect2I size, VIUIFrameParam frame, VIAlphaBlendMode mode, float alpha, unsigned char left)
{
    VIVect2I begin;
    VIVect2I end;
    VIVect2I unused1;
    VIVect2I unused2;

    if (size.x <= 0 || size.y <= 0)
        return 0;
    begin = at;
    end = size + at;
    VIUITexture *leftTop = GetUITexture(frame.leftTop.texture);
    VIUITexture *rightTop = GetUITexture(frame.rightTop.texture);
    VIUITexture *rightBottom = GetUITexture(frame.rightBottom.texture);
    VIUITexture *leftBottom = GetUITexture(frame.leftBottom.texture);
    if (!leftTop || !rightTop || !rightBottom || !leftBottom)
        return -1;
    BlitHorz(begin + VIVect2I(left ? leftTop->size.x : 0, 0), frame.top.texture,
             left ? size.x - leftTop->size.x - rightTop->size.x : size.x - rightTop->size.x, mode, alpha, frame.top.flags);
    BlitHorz(VIVect2I(left ? begin.x + leftBottom->size.x : begin.x, end.y - leftBottom->size.y), frame.bottom.texture,
             left ? size.x - leftBottom->size.x - rightBottom->size.x : size.x - rightBottom->size.x, mode, alpha,
             frame.bottom.flags);
    if (left)
        BlitVert(begin + VIVect2I(0, leftTop->size.y), frame.left.texture, size.y - leftTop->size.y - leftBottom->size.y, mode,
                 alpha, frame.left.flags);
    BlitVert(VIVect2I(end.x - rightTop->size.x, begin.y + rightTop->size.y), frame.right.texture,
             size.y - rightTop->size.y - rightBottom->size.y, mode, alpha, frame.right.flags);
    if (left)
        BlitEx(frame.leftTop.texture, begin, mode, alpha, frame.leftTop.flags);
    BlitEx(frame.rightTop.texture, VIVect2I(end.x - rightTop->size.x, begin.y), mode, alpha, frame.rightTop.flags);
    if (left)
        BlitEx(frame.leftBottom.texture, VIVect2I(begin.x, end.y - leftBottom->size.y), mode, alpha, frame.leftBottom.flags);
    BlitEx(frame.rightBottom.texture, VIVect2I(end.x - rightBottom->size.x, end.y - rightBottom->size.y), mode, alpha,
           frame.rightBottom.flags);
    return 0;
}

int VIUI::BlitStuddedFrame(VIVect2I at, VIVect2I size, VIUIFrameParam frame, VIUIFrameParam studs, int columns, int rows,
                           VIAlphaBlendMode mode, float alpha, unsigned char left)
{
    VIVect2I stud;
    int i;

    BlitFrame(at, size, frame, mode, alpha, left);
    stud = at;
    VIUITexture *texture = GetUITexture(studs.top.texture);
    if (!texture)
        return -1;
    int step = size.x / (columns + 1) - texture->size.x / 2;
    for (i = columns; i > 0; i--) {
        stud.x += step;
        BlitEx(studs.top.texture, stud, mode, alpha, studs.top.flags);
    }
    stud = at;
    texture = GetUITexture(studs.bottom.texture);
    if (!texture)
        return -1;
    stud.y += size.y - texture->size.y;
    step = size.x / (columns + 1) - texture->size.x / 2;
    for (i = columns; i > 0; i--) {
        stud.x += step;
        BlitEx(studs.bottom.texture, stud, mode, alpha, studs.bottom.flags);
    }
    if (left) {
        stud = at;
        texture = GetUITexture(studs.left.texture);
        if (!texture)
            return -1;
        step = size.y / (rows + 1) - texture->size.y / 2;
        for (i = rows; i > 0; i--) {
            stud.y += step;
            BlitEx(studs.left.texture, stud, mode, alpha, studs.left.flags);
        }
    }
    stud = at;
    texture = GetUITexture(studs.right.texture);
    if (!texture)
        return -1;
    stud.x += size.x - texture->size.x;
    step = size.y / (rows + 1) - texture->size.y / 2;
    for (i = rows; i > 0; i--) {
        stud.y += step;
        BlitEx(studs.right.texture, stud, mode, alpha, studs.right.flags);
    }
    return 0;
}
