// VIGUIComboBox::Render: the choice, and the list of all when it is open.
#include "vistation.h"
#include "viguicombobox.h"

extern "C" {
void *memset(void *to, int value, __SIZE_TYPE__ size);
__SIZE_TYPE__ strlen(const char *text);
void free(void *memory);
}

void VIGUIComboBox::Render(float time)
{
    if (!renderer)
        return;
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    if (!station)
        return;
    VIUI *ui = &station->ui;
    rows = popupHeight / ui->TextHeight();
    if (!hideChoice)
        VIGUIText::Render(time);
    if (!open)
        return;
    int atX = x + imageX;
    int atY = y + imageY;
    int popup;
    int right;
    int n = 0;
    VIList<char *> *list = &options;
    VIUIFrameParam frame;
    memset(&frame, 0, sizeof(frame));
    popup = width;
    if (popupWidth != -1)
        popup = popupWidth;
    frame.leftTop.texture = (VIUITexId)0x65;
    frame.top.texture = (VIUITexId)0x66;
    frame.rightTop.texture = (VIUITexId)0x67;
    frame.right.texture = (VIUITexId)0x68;
    frame.rightBottom.texture = (VIUITexId)0x6A;
    frame.bottom.texture = (VIUITexId)0x66;
    frame.leftBottom.texture = (VIUITexId)0x69;
    frame.left.texture = (VIUITexId)0x68;
    VIVect2I area[2];
    right = atX + popup;
    area[0].x = atX;
    area[0].y = atY + height;
    area[1].Set(right, atY + popupHeight + height);
    VIColor32F fill(0.5f, 0.5f, 0.5f, 0.5f);
    ui->FillRectangle(area, &fill);
    ui->BlitFrame(VIVect2I(atX, atY + height), VIVect2I(popup, popupHeight), frame, VIALPHABLEND_3, alpha, 1);
    ptrint it = list->Begin();
    while (it != list->End() && n < top) {
        it = list->Next(it);
        n++;
    }
    int lineHeight = ui->TextHeight();
    int textY = y + height + 5;
    for (int i = 0; i < rows && it != list->End(); i++) {
        VIColor32F textColor = i + n == selection ? rollColor : color;
        ui->font.SetTextColor(textColor);
        const char *text = (*list)[it];
        if (text) {
            int length = strlen(text);
            if (length >= 1024) {
                unsigned short *wide = new unsigned short[length + 1];
                VIString::str8to16(wide, length + 1, text);
                ui->Print(x, textY + i * lineHeight, wide);
                if (wide)
                    delete[] wide;
            } else {
                char *fitted = GetFittedString(text, popup - 16);
                unsigned short wide[1024];
                VIString::str8to16(wide, sizeof(wide), fitted);
                ui->Print(x, textY + i * lineHeight, wide);
                free(fitted);
            }
        }
        it = list->Next(it);
    }
    if (list->Size() > rows) {
        area[0].x = right - 10;
        area[0].y = atY + height + 3;
        area[1].x = right - 5;
        area[1].y = atY + popupHeight + height - 3;
        VIColor32F gray(0.7f, 0.7f, 0.7f, 1.0f);
        ui->FillRectangle(area, &gray);
        float pages = list->Size() - rows + 1;
        int bar = (int)(popupHeight / pages);
        if (bar < 2)
            bar = 2;
        int from = atY + height + 3;
        int to = atY + popupHeight + height - bar - 3;
        float t = (float)top / (float)(list->Size() - rows);
        int barY = (int)(to * t + from * (1.0 - t));
        area[0].x = right - 10;
        area[1].x = right - 5;
        area[0].y = barY;
        area[1].y = barY + bar;
        VIColor32F black(0.0f, 0.0f, 0.0f, 1.0f);
        ui->FillRectangle(area, &black);
    }
}
