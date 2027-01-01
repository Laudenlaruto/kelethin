// VIUI: rectangles, bars and frames, made of the pictures of the user interface.
#include "viui.h"
#include "viraster_class.h"

void VIUI::FillRectangle(const VIVect2I *corners, const VIColor32F *color)
{
    raster->SetSolidFillUIMaterial();
    VIVect2I second(corners[1].x, corners[0].y);
    VIVect2I fourth(corners[0].x, corners[1].y);
    raster->BeginTriFan();
    raster->Color(*color);
    raster->Vertex(corners[0]);
    raster->Vertex(second);
    raster->Vertex(corners[1]);
    raster->Vertex(fourth);
    raster->EndTriFan();
}

// White, with a black inside.
void VIUI::FrameFillRectangle(const VIVect2I *corners)
{
    VIVect2I r[2];
    VIColor32F white(1.0f, 1.0f, 1.0f, 1.0f);
    VIColor32F black(0.0f, 0.0f, 0.0f, 1.0f);
    r[0] = corners[0];
    r[1] = corners[1];
    FillRectangle(r, &white);
    r[0] += VIVect2I(2, 2);
    r[1] -= VIVect2I(2, 2);
    FillRectangle(r, &black);
}

void VIUI::FrameRectangle(const VIVect2I *corners, const VIColor32F *color, int width)
{
    VIVect2I r[2];
    r[0] = corners[0];
    r[1] = corners[1];
    r[1].x = r[0].x + width;
    FillRectangle(r, color);
    r[0] = corners[0];
    r[1] = corners[1];
    r[1].y = r[0].y + width;
    FillRectangle(r, color);
    r[0] = corners[0];
    r[1] = corners[1];
    r[0].x = r[1].x - width;
    FillRectangle(r, color);
    r[0] = corners[0];
    r[1] = corners[1];
    r[0].y = r[1].y - width;
    FillRectangle(r, color);
}

int VIUI::BlitBar(const unsigned short *text, VIColor32F color, VIVect2I at, VIUITexId ends, VIUITexId middle, int width, VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow)
{
    VIVect2I inset;
    VIVect2I textAt;
    VIVect2I to(at);
    VIUITexture *endPicture = GetUITexture(ends);
    VIUITexture *middlePicture = GetUITexture(middle);
    if (!endPicture || !middlePicture)
        return -1;
    BlitEx(ends, to, mode, alpha, 0);
    to.x += endPicture->size.x;
    if (middlePicture->name == VIUIICON_TILE) {
        BlitHorz(to, middle, width - endPicture->size.x * 2, mode, alpha, 0);
    } else {
        VIVect2I size(width - endPicture->size.x * 2, middlePicture->size.y);
        BlitEx(middle, to, size, mode, alpha, 0);
    }
    to.x = at.x + width - endPicture->size.x;
    BlitEx(ends, to, mode, alpha, 1);
    inset.Set(0, 3);
    if (flags == 1)
        textAt.Set(at.x + endPicture->size.x - inset.x, at.y + middlePicture->size.y / 2 - inset.y);
    else
        textAt.Set(at.x + width / 2 - inset.x, at.y + middlePicture->size.y / 2 - inset.y);
    DrawCenteredStringEx(text, textAt.x, textAt.y, color, flags, shadow);
    return 0;
}

int VIUI::BlitBar(const unsigned short *text, VIColor32F color, VIVect2I at, VIUITexId left, VIUITexId right, VIUITexId middle, int width, VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow)
{
    VIVect2I inset;
    VIVect2I textAt;
    VIVect2I to(at);
    VIUITexture *leftPicture = GetUITexture(left);
    VIUITexture *rightPicture = GetUITexture(right);
    VIUITexture *middlePicture = GetUITexture(middle);
    if (!leftPicture || !rightPicture || !middlePicture)
        return -1;
    BlitEx(left, to, mode, alpha, 0);
    to.x += leftPicture->size.x;
    if (middlePicture->name == VIUIICON_TILE) {
        BlitHorz(to, middle, width - leftPicture->size.x - rightPicture->size.x, mode, alpha, 0);
    } else {
        VIVect2I size(width - leftPicture->size.x - rightPicture->size.x, middlePicture->size.y);
        BlitEx(middle, to, size, mode, alpha, 0);
    }
    to.x = at.x + width - rightPicture->size.x;
    BlitEx(right, to, mode, alpha, 0);
    inset.Set(0, 3);
    if (flags == 1)
        textAt.Set(at.x + leftPicture->size.x - inset.x, at.y + middlePicture->size.y / 2 - inset.y);
    else
        textAt.Set(at.x + width / 2 - inset.x, at.y + middlePicture->size.y / 2 - inset.y);
    DrawCenteredStringEx(text, textAt.x, textAt.y, color, flags, shadow);
    return 0;
}

int VIUI::BlitVertBar(VIVect2I at, VIUITexId top, VIUITexId bottom, VIUITexId middle, int height, VIAlphaBlendMode mode, float alpha)
{
    VIVect2I to(at);
    VIUITexture *topPicture = GetUITexture(top);
    VIUITexture *bottomPicture = GetUITexture(bottom);
    VIUITexture *middlePicture = GetUITexture(middle);
    if (!topPicture || !bottomPicture || !middlePicture)
        return -1;
    BlitEx(top, to, mode, alpha, 0);
    to.y += topPicture->size.y;
    if (middlePicture->name == VIUIICON_TILE) {
        BlitVert(to, middle, height - topPicture->size.y - bottomPicture->size.y, mode, alpha, 0);
    } else {
        VIVect2I size(middlePicture->size.x, height - topPicture->size.y - bottomPicture->size.y);
        BlitEx(middlePicture->id, to, size, mode, alpha, 0);
    }
    to.y = at.y + height - bottomPicture->size.y;
    BlitEx(bottom, to, mode, alpha, 0);
    return 0;
}

// Fills the rectangle with whole pictures, and with parts of them on the right and at the bottom.
int VIUI::BlitRect(VIUITexId texture, VIVect2I at, VIVect2I size, VIAlphaBlendMode mode, float alpha)
{
    VIVect2I rest;
    VIUITexture *picture = GetUITexture(texture);
    if (!picture)
        return -1;
    VIVect2I to(at);
    if (picture->name == VIUIICON_TILE) {
        while (to.x + picture->size.x < at.x + size.x) {
            while (to.y + picture->size.y < at.y + size.y) {
                BlitEx(texture, to, mode, alpha, 0);
                to.y += picture->size.y;
            }
            to.x += picture->size.x;
            rest.y = at.y + size.y - to.y;
            to.y = at.y;
        }
        rest.x = at.x + size.x - to.x;
        while (to.y + picture->size.y < at.y + size.y) {
            BlitEx(texture, to, VIVect2I(rest.x, picture->size.y), mode, alpha, 0);
            to.y += picture->size.y;
        }
        to.x = at.x;
        while (to.x + picture->size.x < at.x + size.x) {
            BlitEx(texture, to, VIVect2I(picture->size.x, rest.y), mode, alpha, 0);
            to.x += picture->size.x;
        }
        BlitEx(texture, to, VIVect2I(rest.x, rest.y), mode, alpha, 0);
    } else {
        BlitEx(picture->id, VIVect2I(at.x, at.y), VIVect2I(size.x, size.y), mode, alpha, 0);
    }
    return 0;
}

int VIUI::BlitFillFrame(const VIVect2I at, const VIVect2I size, VIUIFrameParam frame, VIUITexId fill, VIAlphaBlendMode mode, float alpha, unsigned char flags)
{
    VIUITexture *first = GetUITexture(frame.leftTop.texture);
    VIUITexture *last = GetUITexture(frame.rightBottom.texture);
    VIUITexture *picture = GetUITexture(fill);
    if (!first || !last || !picture)
        return -1;
    VIVect2I inside;
    VIVect2I insideSize;
    inside.Set(at.x + first->size.x, at.y + first->size.y);
    insideSize.Set(size.x - first->size.x - last->size.x, size.y - first->size.y - last->size.y);
    BlitRect(fill, inside, insideSize, mode, alpha);
    return BlitFrame(at, size, frame, mode, alpha, flags);
}

int VIUI::BlitFillStuddedFrame(const VIVect2I at, const VIVect2I size, VIUIFrameParam frame, VIUIFrameParam studs, VIUITexId fill, int studsAcross, int studsDown, VIAlphaBlendMode mode, float alpha, unsigned char flags)
{
    VIUITexture *first = GetUITexture(frame.leftTop.texture);
    VIUITexture *last = GetUITexture(frame.rightBottom.texture);
    VIUITexture *picture = GetUITexture(fill);
    if (!first || !last || !picture)
        return -1;
    VIVect2I inside;
    VIVect2I insideSize;
    inside.Set(at.x + first->size.x, at.y + first->size.y);
    insideSize.Set(size.x - first->size.x - last->size.x, size.y - first->size.y - last->size.y);
    BlitRect(fill, inside, insideSize, mode, alpha);
    return BlitStuddedFrame(at, size, frame, studs, studsAcross, studsDown, mode, alpha, flags);
}

// One picture again and again, or stretched.
int VIUI::BlitHorz(VIVect2I at, VIUITexId texture, int length, VIAlphaBlendMode mode, float alpha, unsigned int flags)
{
    if (length <= 0)
        return 0;
    VIVect2I to(at);
    VIUITexture *picture = GetUITexture(texture);
    if (!picture)
        return -1;
    if (picture->name == VIUIICON_TILE) {
        while (to.x + picture->size.x < at.x + length) {
            BlitEx(texture, to, mode, alpha, flags);
            to.x += picture->size.x;
        }
        int rest = at.x + length - to.x;
        BlitEx(texture, to, VIVect2I(rest, picture->size.y), mode, alpha, flags);
    } else {
        VIVect2I size(length, picture->size.y);
        BlitEx(texture, to, size, mode, alpha, flags);
    }
    return 0;
}

// One picture again and again, downwards.
int VIUI::BlitVert(VIVect2I at, VIUITexId texture, int length, VIAlphaBlendMode mode, float alpha, unsigned int flags)
{
    if (length <= 0)
        return 0;
    VIVect2I to(at);
    VIUITexture *picture = GetUITexture(texture);
    if (!picture)
        return -1;
    if (picture->name == VIUIICON_TILE) {
        while (to.y + picture->size.y < at.y + length) {
            BlitEx(texture, to, mode, alpha, flags);
            to.y += picture->size.y;
        }
        int rest = at.y + length - to.y;
        BlitEx(texture, to, VIVect2I(picture->size.x, rest), mode, alpha, flags);
    } else {
        VIVect2I size(picture->size.x, length);
        BlitEx(texture, to, size, mode, alpha, flags);
    }
    return 0;
}
