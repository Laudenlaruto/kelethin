// VIWidget: drawing buttons, input fields, checkboxes and lists.
#include "viuiwindow.h"
#include "viwidget.h"

extern "C" void *memset(void *to, int value, __SIZE_TYPE__ size);

void VIWidget::Render(VIUI *ui, int focus)
{
    VIVect2I at;
    VIColor32F color;
    VIColor32F textColor;

    color = error ? VIColor32F(0.8f, 0.3f, 0.1f, 1.0f) : VIColor32F(1.0f, 1.0f, 0.2f, 1.0f);
    textColor = focus ? VIColor32F(0.0f, 0.0f, 1.0f, 1.0f) : VIColor32F(0.0f, 0.0f, 0.0f, 1.0f);
    int step = type == WIDGET_BUTTON ? 1 : 2;
    if (focus)
        glow = glow + step > 30 ? 30 : glow + step;
    else
        glow = glow - step < 0 ? 0 : glow - step;
    switch (type) {
    case WIDGET_BUTTON: {
        float alpha = glow * (1.0f / 30.0f) * 0.5f + 0.4f;
        ui->BlitHorz(location, (VIUITexId)0xB8, width, VIALPHABLEND_3, alpha, 0);
        ui->BlitEx((VIUITexId)0xB6, location, VIALPHABLEND_3, alpha, 0);
        ui->BlitEx((VIUITexId)0xB7, location + VIVect2I(width - 6, 0), VIALPHABLEND_3, alpha, 0);
        int x = location.x + 8;
        if (flags & WIDGET_CENTERED)
            x += width >> 1;
        ui->DrawCenteredStringEx(label, x, location.y + 11, color, flags & WIDGET_CENTERED ? 3 : 1, 1);
        break;
    }
    case WIDGET_EDIT: {
        at = location + VIVect2I(-glow >> 1, 0);
        ui->BlitHorz(at, (VIUITexId)0xB3, width, VIALPHABLEND_3, 1.0f, 0);
        ui->BlitEx((VIUITexId)0xB1, at, VIALPHABLEND_3, 1.0f, 0);
        ui->BlitEx((VIUITexId)0xB2, at + VIVect2I(width - 6, 0), VIALPHABLEND_3, 1.0f, 0);
        if (labelEnd < 0) {
            int length = ui->TextWidth(label);
            ui->DrawStringEx(label, location.x + labelEnd - length, location.y + 2, color, 1);
        } else {
            ui->DrawStringEx(label, labelEnd, location.y + 2, color, 1);
        }
        const unsigned short *text = FitString(ui, value, width - 16, flags & WIDGET_HIDDEN);
        ui->DrawStringEx(text, location.x - (glow >> 1) + 8, location.y + 3, textColor, 0);
        break;
    }
    case WIDGET_CHECKBOX:
        at = location + VIVect2I(-glow >> 1, 0);
        ui->BlitEx((VIUITexId)(state ? 0xB5 : 0xB4), at, VIALPHABLEND_3, 1.0f, 0);
        if (labelEnd < 0) {
            int length = ui->TextWidth(label);
            ui->DrawStringEx(label, location.x + labelEnd - length, location.y + 2, color, 1);
        } else {
            ui->DrawStringEx(label, labelEnd, location.y + 2, color, 1);
        }
        break;
    case WIDGET_COMBO:
        at = location + VIVect2I(-glow >> 1, 0);
        ui->BlitHorz(at, (VIUITexId)0xB3, width, VIALPHABLEND_3, 1.0f, 0);
        ui->BlitEx((VIUITexId)0xB1, at, VIALPHABLEND_3, 1.0f, 0);
        ui->BlitEx((VIUITexId)0xB2, at + VIVect2I(width - 6, 0), VIALPHABLEND_3, 1.0f, 0);
        if (labelEnd < 0) {
            int length = ui->TextWidth(label);
            ui->DrawStringEx(label, location.x + labelEnd - length, location.y + 2, color, 1);
        } else {
            ui->DrawStringEx(label, labelEnd, location.y + 2, color, 1);
        }
        if (flags & WIDGET_NUMBERS) {
            unsigned short number[32];
            VIString::snprintf16(number, sizeof(number), "%d", first + state);
            const unsigned short *text = FitString(ui, number, width - 16, 0);
            ui->DrawStringEx(text, location.x - (glow >> 1) + 8, location.y + 3, textColor, 0);
        } else {
            const unsigned short *text = FitString(ui, options[state], width - 16, 0);
            ui->DrawStringEx(text, location.x - (glow >> 1) + 8, location.y + 3, textColor, 0);
        }
        break;
    }
}

void VIWidget::RenderOverlay(VIUI *ui)
{
    if (type == WIDGET_COMBO) {
        VIVect2I at = location + VIVect2I(-glow >> 1, 0);
        VIUIFrameParam frame;
        VIVect2I area[2];
        int height = ui->TextHeight();
        if (selection < top)
            top = selection;
        if (selection >= top + rows)
            top = selection - rows + 1;
        int size = rows * height + 8;
        memset(&frame, 0, sizeof(frame));
        frame.leftTop.texture = (VIUITexId)0x65;
        frame.top.texture = (VIUITexId)0x66;
        frame.rightTop.texture = (VIUITexId)0x67;
        frame.right.texture = (VIUITexId)0x68;
        frame.rightBottom.texture = (VIUITexId)0x6A;
        frame.bottom.texture = (VIUITexId)0x66;
        frame.leftBottom.texture = (VIUITexId)0x69;
        frame.left.texture = (VIUITexId)0x68;
        VIColor32F fill(0.5f, 0.5f, 0.5f, 0.5f);
        VIColor32F selected(0.0f, 0.0f, 1.0f, 1.0f);
        VIColor32F normal(0.0f, 0.0f, 0.0f, 1.0f);
        area[0].x = at.x;
        area[1].x = area[0].x + width;
        area[0].y = at.y + 26;
        area[1].y = area[0].y + size;
        ui->FillRectangle(area, &fill);
        ui->BlitFrame(area[0], VIVect2I(width, size), frame, VIALPHABLEND_3, 1.0f, 1);
        for (int i = 0; i < rows; i++) {
            if (flags & WIDGET_NUMBERS) {
                unsigned short number[32];
                VIString::snprintf16(number, sizeof(number), "%d", first + top + i);
                const unsigned short *text = FitString(ui, number, width - 16, 0);
                ui->DrawStringEx(text, area[0].x + 8, area[0].y + i * height + 3, top + i == selection ? selected : normal, 0);
            } else {
                const unsigned short *text = FitString(ui, options[top + i], width - 16, 0);
                ui->DrawStringEx(text, area[0].x + 8, area[0].y + i * height + 3, top + i == selection ? selected : normal, 0);
            }
        }
        area[0].x = area[1].x - 8;
        fill.Set(0.4f, 0.4f, 0.4f, 1.0f);
        ui->FillRectangle(area, &fill);
        int track = area[1].y - area[0].y - 4;
        int bar = track * rows / count;
        bar = bar < 8 ? 8 : bar;
        area[0].y += (track - bar) * top / (count - rows) + 2;
        area[1].y = area[0].y + bar;
        area[0].x += 2;
        area[1].x -= 2;
        fill.Set(0.0f, 0.0f, 0.0f, 1.0f);
        ui->FillRectangle(area, &fill);
    }
}
