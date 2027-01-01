// VIGUIText, VIGUIButton and VIGUIComboBox: what the player does with them.
#include "vistation.h"
#include "viguibutton.h"
#include "viguicombobox.h"

extern "C" {
char *__wrap_strdup(const char *s);
void *malloc(__SIZE_TYPE__ size);
__SIZE_TYPE__ strlen(const char *s);
char *strcpy(char *to, const char *from);
int sprintf(char *text, const char *format, ...);
}

int VIGUIButton::OnKeyDown(int key)
{
    if (!renderer)
        return 0;
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    VIUI *ui = &station->ui;
    if (!station)
        return 0;
    if (key == 134) {
        if (nextPage) {
            ui->SoundPlay((VIUISoundId)13);
            renderer->AddPage(nextPage);
        }
        if (action) {
            ui->SoundPlay((VIUISoundId)13);
            renderer->ActionOccured(action);
        }
    }
    return 0;
}

void VIGUIComboBox::SetValue(int index)
{
    VIGUIStringDataModel *strings = GetStringDataModel();
    if (strings) {
        int n = 0;
        for (ptrint i = options.Begin(); i != options.End(); i = options.Next(i)) {
            if (n == index) {
                char *text = options[i];
                if (text) {
                    selection = n;
                    strings->SetString(text);
                }
                return;
            }
            n++;
        }
    }
}

// A copy of the string, without the characters at its end that do not fit.
char *VIGUIText::GetFittedString(const char *string, int width)
{
    if (!string)
        return 0;
    if (width < 0)
        return __wrap_strdup(string);
    if (!renderer)
        return 0;
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    if (!station)
        return 0;
    VIUI *ui = &station->ui;
    int length = strlen(string);
    int cut = 0;
    char *copy = (char *)malloc(length + 1);
    strcpy(copy, string);
    while (width < ui->font.GetStringWidth(ui->raster, ui->dictionary, copy) && cut < length) {
        copy[length - cut] = 0;
        cut++;
    }
    return copy;
}
