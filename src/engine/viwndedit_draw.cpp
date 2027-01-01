// VIWndEdit::OnDrawSelf: the field, its text, and the keyboard for the pad.
#include "vigameoptions.h"
#include "viwndedit.h"
#include "viuiwindow.h"

extern "C" {
void *memset(void *to, int value, __SIZE_TYPE__ size);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
}

VIGameOptions *VIGetGameOptions();

extern int gKeyboardAttached;
extern int sCompactKeyboard;
extern float sTranslucency;
extern signed char sKeyMap[6][11];

void VIWndEdit::OnDrawSelf()
{
    VIUI *ui = UI();
    long now = VITimer::GetTime();
    VIColor32F black(0.0f, 0.0f, 0.0f, fade);
    VIColor32F white(1.0f, 1.0f, 1.0f, fade);
    float time = (now - keyTime) * 0.001f;
    keyTime = now;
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

    VIVect2I at;
    VIVect2I whole;

    fade += time * 5.0f;
    white.a = black.a = fade = fade < sTranslucency ? fade : sTranslucency;
    struckLight -= time * 5.0f;
    struckLight = struckLight > 0.0f ? struckLight : 0.0f;
    if (blinkOn == -1) {
        blink -= time * 2.0f;
        blink = blink > 0.0f ? blink : 0.0f;
        if (blink == 0.0f)
            blinkOn = 1;
    } else {
        blink += time * 3.0f;
        blink = blink < 1.0f ? blink : 1.0f;
        if (blink == 1.0f)
            blinkOn = -1;
    }
    sCompactKeyboard = gKeyboardAttached && VIGetGameOptions()->compactKeyboard;
    at = leftTop;
    whole.x = 452;
    whole.y = sCompactKeyboard ? displayRows * 17 + 42 : displayRows * 17 + 203;
    if (sCompactKeyboard)
        whole.y += 26;
    size = whole;
    if (!sCompactKeyboard) {
        if (cursor.x != oldCursor.x || cursor.y != oldCursor.y) {
            cursorLight += time * 15.0f;
            if (cursorLight >= 1.0f) {
                cursorLight = 0.0f;
                oldCursor = cursor;
            }
        }
        if (pressed < 140) {
            if (pressed >= 136) {
                repeatDelay -= time;
                if (repeatDelay <= 0.0f) {
                    repeatDelay = 0.05f;
                    if (pressed == 138)
                        MoveCursor(0, -1);
                    else if (pressed == 139)
                        MoveCursor(0, 1);
                    else if (pressed == 136)
                        MoveCursor(-1, 0);
                    else if (pressed == 137)
                        MoveCursor(1, 0);
                }
            }
        }
    }
    ui->Begin2D();
    if (title[0]) {
        int width = ui->TextWidth(title) + 50;
        VIVect2I place;
        place.x = at.x + (whole.x >> 1) - (width >> 1);
        place.y = at.y - 28;
        ui->BlitBar(title, white, place, (VIUITexId)0x21, (VIUITexId)0x22, width, VIALPHABLEND_3, fade, 0, 1);
    }
    ui->BlitRect((VIUITexId)0x33, at, whole, VIALPHABLEND_3, fade);
    ui->BlitFrame(at, whole, frames[0], VIALPHABLEND_3, fade, 1);
    ui->BlitFillFrame(at + VIVect2I(16, 16), VIVect2I(420, displayRows * 17 + 8), frames[3], (VIUITexId)0x60, VIALPHABLEND_3, fade, 1);
    unsigned short hint[64];
    if (!sCompactKeyboard) {
        at.x += 325;
        at.y += displayRows * 17 + 28;
        ui->BlitEx((VIUITexId)0xC1, VIVect2I(at.x - 5, at.y + 4), VIALPHABLEND_3, fade * 0.75f, 0);
        VIString::snprintf16(hint, sizeof(hint), "= %S", ui->GetString(0x389));
        ui->DrawStringEx(hint, at.x + 30, at.y, white, 1);
        at.y += 27;
        ui->BlitEx((VIUITexId)0xC2, VIVect2I(at.x - 5, at.y + 4), VIALPHABLEND_3, fade * 0.75f, 0);
        VIString::snprintf16(hint, sizeof(hint), "= %S", ui->GetString(0x38D));
        ui->DrawStringEx(hint, at.x + 30, at.y, white, 1);
        at.y += 27;
        ui->BlitEx((VIUITexId)0x47, VIVect2I(at.x + 3, at.y + 5), VIALPHABLEND_3, fade * 0.75f, 0);
        VIString::snprintf16(hint, sizeof(hint), "= %S", ui->GetString(0x38C));
        ui->DrawStringEx(hint, at.x + 30, at.y, white, 1);
        if (spaces) {
            at.y += 27;
            ui->BlitEx((VIUITexId)0x45, VIVect2I(at.x + 3, at.y + 5), VIALPHABLEND_3, fade * 0.75f, 0);
            VIString::snprintf16(hint, sizeof(hint), "= %S", ui->GetString(0x38B));
            ui->DrawStringEx(hint, at.x + 30, at.y, white, 1);
        }
        at.y += 27;
        ui->BlitEx((VIUITexId)0x48, VIVect2I(at.x + 3, at.y + 5), VIALPHABLEND_3, fade * 0.75f, 0);
        VIString::snprintf16(hint, sizeof(hint), "= %S", ui->GetString(0x2F1));
        ui->DrawStringEx(hint, at.x + 30, at.y, white, 1);
        at = leftTop + VIVect2I(16, displayRows * 17 + 28);
        for (int row = 0; row < 6; row++) {
            for (int column = 0; column < 11; column++) {
                VIVect2I key;
                key = at;
                key.x += column * 27;
                key.y += row * 27;
                if (sKeyMap[row][column]) {
                    ui->BlitEx((VIUITexId)0x6B, key, VIALPHABLEND_3, fade * 0.75f, 0);
                    if (sKeyMap[row][column] == 5)
                        ui->BlitEx((VIUITexId)0xCC, key, VIALPHABLEND_3, blink * fade * 0.75f, 0);
                    if (sKeyMap[row][column] >= 32) {
                        char text[2];
                        text[0] = sKeyMap[row][column];
                        text[1] = 0;
                        if (text[0] >= 'A' && text[0] <= 'Z') {
                            if ((!upper && !shifted && !capsLock) || (capsLock == 1 && (upper == 1 || shifted == 1)))
                                text[0] += 32;
                        }
                        const VIColor32F *shade = &black;
                        VIFont *font = &ui->font;
                        font->SetTextColor(*shade);
                        font->DrawCenteredString(ui->raster, ui->dictionary, text, key.x + 14, key.y + 12, 0);
                        font->SetTextColor(white);
                        font->DrawCenteredString(ui->raster, ui->dictionary, text, key.x + 13, key.y + 11, 0);
                    } else {
                        switch (sKeyMap[row][column]) {
                        case 1:
                            ui->BlitEx((VIUITexId)0x9A, key + VIVect2I(4, 8), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 2:
                            ui->BlitEx((VIUITexId)0x9B, key + VIVect2I(4, 8), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 3:
                            ui->BlitEx((VIUITexId)0x70, key + VIVect2I(7, 8), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 5:
                            ui->BlitEx((VIUITexId)0x9C, key + VIVect2I(4, 8), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 6:
                            ui->BlitEx((VIUITexId)0x6F, key + VIVect2I(7, 7), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 7:
                            ui->BlitEx((VIUITexId)0xE2, key + VIVect2I(7, 7), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 8:
                            ui->BlitEx((VIUITexId)0xE2, key + VIVect2I(7, 7), VIALPHABLEND_3, fade * 0.8f, 2);
                            break;
                        case 9:
                            ui->BlitEx((VIUITexId)0x71, key + VIVect2I(7, 7), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 10:
                            ui->BlitEx((VIUITexId)0x71, key + VIVect2I(7, 7), VIALPHABLEND_3, fade * 0.8f, 1);
                            break;
                        case 11:
                            ui->BlitEx((VIUITexId)0xA9, key + VIVect2I(9, 10), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 12:
                            ui->BlitEx((VIUITexId)0xAA, key + VIVect2I(7, 8), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 13:
                            ui->BlitEx((VIUITexId)0xAB, key + VIVect2I(10, 13), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 14:
                            ui->BlitEx((VIUITexId)0xAC, key + VIVect2I(7, 7), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 15:
                            ui->BlitEx((VIUITexId)0x72, key + VIVect2I(8, 16), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        case 16:
                            ui->BlitEx((VIUITexId)0xAB, key + VIVect2I(10, 7), VIALPHABLEND_3, fade * 0.8f, 0);
                            break;
                        }
                    }
                    if (struck.x == column && struck.y == row)
                        ui->BlitEx((VIUITexId)0x6C, key, VIALPHABLEND_3, fade * struckLight * 0.6f, 0);
                }
            }
        }
        VIVect2I from = leftTop + VIVect2I(16, displayRows * 17 + 28) + VIVect2I(oldCursor.x * 27, oldCursor.y * 27);
        VIVect2I to = leftTop + VIVect2I(16, displayRows * 17 + 28) + VIVect2I(cursor.x * 27, cursor.y * 27);
        float moved = 1.0f - cursorLight;
        moved = 1.0f - moved * moved;
        VIVect2I mark;
        mark.x = from.x + (int)((to.x - from.x) * moved);
        mark.y = from.y + (int)((to.y - from.y) * moved);
        mark.x -= 4;
        mark.y += 5;
        ui->BlitEx((VIUITexId)0x59, mark, VIALPHABLEND_3, fade, 0);
    } else {
        at = leftTop + VIVect2I(16, displayRows * 17 + 28);
        ui->BlitEx((VIUITexId)0xC2, VIVect2I(at.x + 3, at.y + 4), VIALPHABLEND_3, fade * 0.75f, 0);
        VIString::snprintf16(hint, sizeof(hint), "%S", ui->GetString(0x38D));
        ui->DrawStringEx(hint, at.x + 39, at.y, white, 1);
        at = leftTop + VIVect2I(16, displayRows * 17 + 28);
        at.x += 105;
        ui->BlitEx((VIUITexId)0x48, VIVect2I(at.x + 3, at.y + 5), VIALPHABLEND_3, fade * 0.75f, 0);
        VIString::snprintf16(hint, sizeof(hint), "%S", ui->GetString(0x2F1));
        ui->DrawStringEx(hint, at.x + 23, at.y, white, 1);
        if (multiline) {
            at = leftTop + VIVect2I(16, displayRows * 17 + 28);
            at.x += 260;
            const unsigned short *alt = ui->GetString(0x389);
            const unsigned short *enter = ui->GetString(0x38A);
            const unsigned short *done = ui->GetString(0x38D);
            VIString::snprintf16(hint, sizeof(hint), "%S+%S = %S", alt, enter, done);
            ui->DrawStringEx(hint, at.x, at.y, white, 1);
        }
    }
    ComputeTextRows();
    VIVect2I place;
    GetCaretPos(&place);
    if (place.y < topRow)
        topRow = place.y;
    else if (place.y >= topRow + displayRows)
        topRow = place.y - displayRows + 1;
    VIVect2I bar[2];
    int y = leftTop.y + 16;
    bar[0].x = leftTop.x + 22;
    bar[0].y = leftTop.y + 21;
    for (int row = topRow; row < topRow + displayRows; row++) {
        unsigned short line[256];
        if (row < lineCount) {
            memcpy(line, lines[row].start, lines[row].length * 2);
            line[lines[row].length] = 0;
            for (int i = 0; i < lines[row].length; i++) {
                if (line[i] == '\n')
                    line[i] = ' ';
                else if (hidden == 1)
                    line[i] = '*';
            }
            const VIColor32F *shade = &black;
            ui->font.SetTextColor(*shade);
            ui->Print(leftTop.x + 23, y + 1, line);
            ui->font.SetTextColor(white);
            ui->Print(leftTop.x + 22, y, line);
        }
        if (place.y == row) {
            line[place.x] = 0;
            int width = ui->TextWidth(line);
            bar[0].x = leftTop.x + width + 22;
            bar[0].y = y + 5;
        }
        y += ui->TextHeight() - 4;
    }
    if (((VITimer::GetTime() - blinkTime) / 500 & 1) == 0) {
        bar[1].x = bar[0].x + 2;
        bar[1].y = bar[0].y + ui->TextHeight() - 5;
        ui->FillRectangle(bar, &white);
    }
    ui->End2D();
}
