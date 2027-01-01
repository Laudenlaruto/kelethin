// VIWndEdit: breaking the text into lines, and moving the caret and the cursor on the keyboard for the pad.
#pragma implementation "viwndedit.h"
#define VIWNDEDIT_INLINE_SOUND
#define VIWNDEDIT_INLINE_CARET
#include "viwndedit.h"
#include "viuiwindow.h"

extern "C" {
void *memset(void *to, int value, __SIZE_TYPE__ size);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
}

extern int sCompactKeyboard;
extern signed char sKeyMap[6][11];

VIWndEdit::VIWndEdit()
{
    text = 0;
    lines = 0;
    SetMaxTextLen(64);
    ClearText();
    param1 = 0;
    param2 = 0;
    leftTop = VIVect2I(16, 40);
    cursorLight = 0;
    fade = 0;
    blink = 0;
    struckLight = 0;
    upper = 0;
    shifted = 0;
    capsLock = 0;
    blinkTime = 0;
    cursor = VIVect2I(0, 0);
    oldCursor = VIVect2I(0, 0);
    blinkOn = 1;
    struck = VIVect2I(0, 0);
    hidden = 0;
    topRow = 0;
    caret = 0;
    multiline = 0;
    spaces = 1;
    SetDisplayRows(2);
    EnableCr(0);
    title[0] = 0;
    keyTime = 0;
}

VIWndEdit::~VIWndEdit()
{
    if (text)
        delete[] text;
    if (lines)
        delete[] lines;
}

void VIWndEdit::ComputeTextRows()
{
    VIUI *ui = UI();
    unsigned short row[256];
    int i = 0;
    int space = 0;
    for (int n = 0; n < maxLength; n++) {
        lines[n].start = 0;
        lines[n].length = 0;
        lines[n].newline = 0;
    }
    lineCount = 0;
    const unsigned short *start = text;
    while (text[i]) {
        if (text[i] == ' ')
            space = i;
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
            memcpy(row, start, length * sizeof(unsigned short));
            row[&text[i] - start] = 0;
            if (ui->TextWidth(row) >= 389) {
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

bool VIWndEdit::MoveCaretUp()
{
    VIUI *ui = UI();
    VIVect2I position;
    unsigned short row[256];
    int i;
    ResetBlink();
    GetCaretPos(&position);
    if (position.y == 0)
        return false;
    if (!lines[position.y].start) {
        caret = 0;
        for (i = 0; i < position.y - 1; i++)
            caret += lines[i].length;
        return true;
    }
    if (selection == -1) {
        memcpy(row, lines[position.y].start, position.x * sizeof(unsigned short));
        row[position.x] = 0;
        selection = ui->TextWidth(row);
    }
    Line *line = &lines[position.y - 1];
    for (i = 0; i < line->length; i++) {
        memcpy(row, line->start, (i + 1) << 1);
        row[i + 1] = 0;
        if (ui->TextWidth(row) > selection) {
            caret = caret - position.x - (line->length - i);
            return true;
        }
    }
    caret = caret - position.x - 1;
    return true;
}

bool VIWndEdit::MoveCaretDown()
{
    VIUI *ui = UI();
    VIVect2I position;
    unsigned short row[256];
    int i;
    ResetBlink();
    GetCaretPos(&position);
    if (!lines[position.y + 1].start) {
        if (lines[position.y].newline) {
            caret += lines[position.y].length - position.x;
            return true;
        }
        return false;
    }
    if (!lines[position.y].start)
        return false;
    if (selection == -1) {
        memcpy(row, lines[position.y].start, position.x * sizeof(unsigned short));
        row[position.x] = 0;
        selection = ui->TextWidth(row);
    }
    Line *line = &lines[position.y + 1];
    for (i = 0; i < line->length; i++) {
        memcpy(row, line->start, (i + 1) << 1);
        row[i + 1] = 0;
        if (ui->TextWidth(row) > selection) {
            caret = caret + (lines[position.y].length - position.x) + i;
            return true;
        }
    }
    caret = caret + (lines[position.y].length - position.x) + line->length - 1;
    return true;
}

// One key further; past the edge it goes on at the other side, and places without a key are left out.
void VIWndEdit::MoveCursor(int x, int y)
{
    VIUI *ui = UI();
    int step[2] = { x, y };
    ui->SoundPlay(VIUISOUND_KEY);
    for (int axis = 0; axis < 2; axis++) {
        if (step[axis]) {
            int end, first;
            cursorLight = 0.0f;
            if (cursor.x != oldCursor.x || cursor.y != oldCursor.y)
                oldCursor = cursor;
            cursor[axis] += step[axis];
            if (step[axis] < 0) {
                first = axis ? 5 : 10;
                end = -1;
            } else {
                first = 0;
                end = axis ? 6 : 11;
            }
            if (cursor[axis] == end) {
                cursor[axis] = first;
                oldCursor = cursor;
            }
            while (!sKeyMap[cursor.y][cursor.x]) {
                cursor[axis] += step[axis];
                if (cursor[axis] == end) {
                    cursor[axis] = first;
                    oldCursor = cursor;
                }
            }
            if (axis == 0 && cursor[0] == 10)
                repeatDelay = 0.25f;
        }
    }
}

void VIWndEdit::OnKeyUp(int key)
{
    if (key == pressed)
        pressed = 0;
    if (sCompactKeyboard == 1)
        return;
    switch (key) {
    case 136:
    case 137:
    case 138:
    case 139:
        break;
    case 142:
        shifted = 0;
        pressed = 0;
        break;
    default:
        pressed = 0;
        break;
    }
}
