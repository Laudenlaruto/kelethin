// VIGUIObject::Render: the picture, frame or colour behind every element of a page.
#include "vistation.h"

enum { SELECT_NONE, SELECT_SLIDE, SELECT_FADE, SELECT_FADE_TO };
enum { TILE_NONE, TILE_HORIZONTAL, TILE_VERTICAL, TILE_BOTH };

extern VIUIFrameParam g_frameTiles[];
extern VIUITexId g_tileTexIds[];

static inline bool HasTexture(const VIUIFrameParam::Part &part) { return part.texture != 0; }

void VIGUIObject::Render(float time)
{
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    if (!station)
        return;
    VIUIFrameParam::Part tile;
    tile.texture = texture;
    if (selected && rollTexture)
        tile.texture = rollTexture;
    switch (selectEffect) {
    case SELECT_FADE:
        if (selected)
            targetAlpha = selectedAlpha;
        else
            targetAlpha = restAlpha;
        if (alpha != targetAlpha) {
            if (alpha < targetAlpha)
                alpha += alphaStep;
            else
                alpha -= alphaStep;
        }
        break;
    case SELECT_FADE_TO:
        if (alpha != targetAlpha) {
            if (alpha < targetAlpha)
                alpha += alphaStep;
            else
                alpha -= alphaStep;
        }
        break;
    }
    switch (selectEffect) {
    case SELECT_NONE:
        break;
    case SELECT_SLIDE:
        if (selected)
            targetX = selectedX;
        else
            targetX = restX;
        if (x != targetX) {
            if (x < targetX)
                x++;
            else
                x--;
        }
        break;
    }
    int atX = x + imageX;
    int atY = y + imageY;
    float opacity = alpha;
    VIAlphaBlendMode mode = VIALPHABLEND_3;
    VIUI *ui = &station->ui;
    if (HasTexture(tile)) {
        if (tileType == TILE_NONE) {
            ui->BlitEx(tile.texture, VIVect2I(atX, atY), mode, opacity, 0);
        } else if (tileType == TILE_HORIZONTAL) {
            if (!capTexture)
                ui->BlitHorz(VIVect2I(atX, atY), tile.texture, width, mode, opacity, 0);
            else
                ui->BlitBar("", VIColor32F(), VIVect2I(atX, atY), capTexture, tile.texture, width, mode, opacity, 0, 1);
        } else if (tileType == TILE_VERTICAL) {
            ui->BlitVert(VIVect2I(atX, atY), tile.texture, height, mode, opacity, 0);
        } else if (tileType == TILE_BOTH) {
            ui->BlitRect(tile.texture, VIVect2I(atX, atY), VIVect2I(width, height), mode, opacity);
        }
    } else if (HasTiles()) {
        if (width != -1 && height != -1)
            ui->BlitFillFrame(VIVect2I(atX, atY), VIVect2I(width, height), g_frameTiles[tileSet], g_tileTexIds[tileSet],
                              mode, 1.0f, 1);
    } else if (background.a > 0.001f) {
        VIVect2I corners[2];
        corners[0] = VIVect2I(atX, atY);
        corners[1] = VIVect2I(atX + width, atY + height);
        FillRectangle(corners, &background, mode);
    } else {
        int picture = textureID;
        if (selected && rollTextureID != -1)
            picture = rollTextureID;
        ui->Blit(picture, VIVect2I(atX, atY), mode, 1.0f, 0);
    }
}
