// VIWndEula: the licence text in lines, its window and its keys. The class is partial.
#include "viwndmessage.h"
#include "vistation.h"
#include "viwndeula.h"

extern "C" void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);

class VIApp {
};

// CR and LF break the lines, and spaces where the text is too wide.
void VIWndEula::ComputeTextRows()
{
    VIUI *ui = UI();
    unsigned short row[256];
    int i = 0;
    int space = 0;
    for (int n = 0; n < 32; n++) {
        lines[n].start = 0;
        lines[n].length = 0;
        lines[n].newline = 0;
    }
    lineCount = 0;
    const unsigned short *start = text;
    while (text[i]) {
        if (text[i] == '\r')
            text[i] = ' ';
        if (text[i] == '\n') {
            lines[lineCount].start = start;
            lines[lineCount].length = &text[i] + 1 - start;
            lines[lineCount].newline = 1;
            lineCount++;
            i++;
            start = &text[i];
            space = 0;
        } else {
            int length = &text[i] - start;
            if (text[i] == ' ')
                space = i;
            memcpy(row, start, length * sizeof(unsigned short));
            row[&text[i] - start] = 0;
            if (ui->TextWidth(row) > window.Width() - 100) {
                lines[lineCount].start = start;
                if (space) {
                    lines[lineCount].newline = 1;
                    lines[lineCount].length = &text[space] + 1 - start;
                    i = space + 1;
                    start = &text[i];
                } else {
                    lines[lineCount].newline = 1;
                    lines[lineCount].length = &text[i] - start;
                    start = &text[i];
                }
                lineCount++;
                space = 0;
            } else {
                i++;
            }
        }
    }
    if (&text[i] - start) {
        lines[lineCount].start = start;
        lines[lineCount].length = &text[i] - start;
        lineCount++;
    }
}

void VIWndEula::OnDrawSelf()
{
    VIUI *ui = UI();
    unsigned short text[256];
    unsigned short prompt[512];
    if (answered)
        window.ResetTickPulse();
    if (changed) {
        ComputeTextRows();
        changed = 0;
        topRow = 0;
    }
    if (repeatDelay) {
        if (--repeatDelay == 0) {
            repeatDelay = 2;
            if (repeatDirection > 0)
                Down();
            else
                Up();
        }
    }
    ui->Begin2D();
    window.Draw();
    float amount = (float)topRow / (float)(lineCount - 17);
    window.DrawFrameVScroll(40, 0, window.Width() - 80, 16, amount);
    for (int i = 0; i < 16; i++) {
        const unsigned short *start = lines[i + topRow].start;
        if (!start)
            break;
        VIString::strcpy16(text, lines[i + topRow].length * sizeof(unsigned short), lines[i + topRow].start);
        text[lines[i + topRow].length] = 0;
        window.Text(text, 40, i, VIUICOLOR_NORMAL, 0);
    }
    VIString::snprintf16(prompt, sizeof(prompt), "|c %S", ui->GetString(750));
    window.Text(prompt, window.Width() / 2 - 40, 17, accept ? VIUICOLOR_NORMAL : VIUICOLOR_SELECTED, 0);
    ui->End2D();
}

void VIWndEula::OnKeyDown(int key)
{
    char unused[4096];
    VIStation *station = (VIStation *)GetAppPtr();
    repeatDelay = 0;
    switch (key) {
    case 136:
        if (!answered && accept == 1) {
            UI()->SoundPlay(VIUISOUND_KEY);
            accept = 0;
            window.ResetTickPulse();
        }
        break;
    case 137:
        if (!answered && accept == 0) {
            UI()->SoundPlay(VIUISOUND_KEY);
            accept = 1;
            window.ResetTickPulse();
        }
        break;
    case 138:
        if (!answered) {
            repeatDelay = 10;
            repeatDirection = -1;
            Up();
        }
        break;
    case 139:
        if (!answered) {
            repeatDelay = 10;
            repeatDirection = 1;
            Down();
        }
        break;
    case 134:
    case 135:
        UI()->SoundPlay(VIUISOUND_ALERT);
        station->EulaComplete(1);
        break;
    }
}
