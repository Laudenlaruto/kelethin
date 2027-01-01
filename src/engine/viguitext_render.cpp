// VIGUIText::Render.
#include "vistation.h"
#include "viguitext.h"

extern "C" {
void *memset(void *to, int value, __SIZE_TYPE__ size);
__SIZE_TYPE__ strlen(const char *text);
void free(void *memory);
}

void VIGUIText::Render(float time)
{
    if (!renderer)
        return;
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    if (!station)
        return;
    VIUI *ui = &station->ui;
    if (!model)
        return;
    const char *text = Strings()->GetString();
    if (!text)
        return;
    VIGUIObject::Render(time);
    int atX = x;
    int atY = y;
    if (alignment == 1) {
        int textWidth = ui->TextWidth(text);
        int textHeight = ui->TextHeight();
        atX = x + width / 2 - textWidth / 2;
        atY = y + height / 2 - textHeight / 2;
    }
    VIColor32F textColor = selected ? rollColor : color;
    textColor.a = 1.0f;
    VIFont *font = &ui->font;
    font->SetTextColor(textColor);
    if (!wrap) {
        char *fitted = GetFittedString(text, width - 10);
        if (fitted) {
            if (password)
                memset(fitted, '*', strlen(fitted));
            int length = strlen(fitted);
            unsigned short *allocated = 0;
            unsigned short wide[1024];
            if (length >= 1021) {
                allocated = new unsigned short[length + 1];
                VIString::str8to16(allocated, length + 1, fitted);
            } else {
                VIString::str8to16(wide, sizeof(wide), fitted);
            }
            if (ellipses) {
                ellipsesTime++;
                if (ellipsesTime > 120)
                    ellipsesTime = 0;
                if (ellipsesTime < 30)
                    VIString::snprintf16(wide, sizeof(wide), wide);
                else if (ellipsesTime < 60)
                    VIString::snprintf16(wide, sizeof(wide), "%S.", wide);
                else if (ellipsesTime < 90)
                    VIString::snprintf16(wide, sizeof(wide), "%S..", wide);
                else
                    VIString::snprintf16(wide, sizeof(wide), "%S...", wide);
            }
            if (shadow) {
                VIColor32F black(0.0f, 0.0f, 0.0f, 0.5f);
                font->SetTextColor(black);
                font->DrawString(ui->raster, ui->dictionary, wide, atX + 1, atY + 1);
                font->DrawString(ui->raster, ui->dictionary, wide, atX + 2, atY + 2);
            }
            font->SetTextColor(textColor);
            font->DrawString(ui->raster, ui->dictionary, wide, atX, atY);
            free(fitted);
            if (allocated)
                delete[] allocated;
        }
    } else {
        VIUIWindow window;
        int middleX = x + width / 2;
        int middleY = y + height / 2;
        int rows = height;
        rows /= font->GetHeight(ui->raster, ui->dictionary);
        window.Init(ui, VIVect2I(0, 0), VIVect2I(middleX, middleY), width, rows, 0);
        window.TextBox(window.T(text), 0, 0, width, rows, textColor, 0);
    }
    VIColor32F white(1.0f, 1.0f, 1.0f, 1.0f);
    font->SetTextColor(white);
}
