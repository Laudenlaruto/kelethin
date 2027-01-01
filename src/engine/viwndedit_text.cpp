// VIWndEdit: its text, getting the focus, and the keys.
#define VIWNDEDIT_INLINE_SOUND
#include "viwndedit.h"
#include "viuiwindow.h"

extern "C" void *memmove(void *to, const void *from, __SIZE_TYPE__ size);

extern int sCompactKeyboard;
extern signed char sKeyMap[6][11];

void VIWndEdit::SetMaxTextLen(int length)
{
    maxLength = length;
    if (text)
        delete[] text;
    if (lines)
        delete[] lines;
    text = new unsigned short[length];
    lines = new Line[length];
    text[0] = 0;
    int count = maxLength;
    Line *line = lines;
    for (int i = 0; i < count; i++) {
        line[i].start = 0;
        line[i].length = 0;
        line[i].newline = 0;
    }
    lineCount = 0;
    topRow = 0;
    SetCaretOffset(0);
}

void VIWndEdit::OnMessage(VIWnd *wnd, int message, ptrint a, ptrint b)
{
    if (message == 295) {
        if ((VIWnd *)b == this) {
            keyTime = VITimer::GetTime();
            blinkOn = 1;
            struck.Set(0, 0);
            capsLock = 0;
            pressed = 0;
            cursor.Set(0, 0);
            fade = 0;
            blink = 0;
            struckLight = 0;
            repeatDelay = 0;
            sKeyMap[5][9] = multiline ? 6 : 0;
            upper = 0;
            shifted = 0;
            sCompactKeyboard = 1;
        }
    } else {
        VIWnd::OnMessage(wnd, message, a, b);
    }
}

int VIWndEdit::Backspace()
{
    ResetBlink();
    if (CaretOffset() > 0) {
        memmove(&text[CaretOffset() - 1], &text[CaretOffset()], (maxLength - CaretOffset()) * sizeof(unsigned short));
        SetCaretOffset(CaretOffset() - 1);
        return 1;
    }
    return 0;
}

int VIWndEdit::Insert(unsigned short c)
{
    if (!spaces && c == ' ')
        return 0;
    if (CaretOffset() + 1 >= maxLength)
        return 0;
    ResetBlink();
    memmove(text + CaretOffset() + 1, text + CaretOffset(), (maxLength - CaretOffset() - 1) * sizeof(unsigned short));
    text[maxLength - 1] = 0;
    text[CaretOffset()] = c;
    SetCaretOffset(CaretOffset() + 1);
    return 1;
}

void VIWndEdit::OnKeyDown(int key)
{
    VIUI *ui = UI();

    pressed = 0;
    if (key >= 'A' && key <= 'Z') {
        PlayActionSound(Insert(key));
    }
    if (key >= 'a' && key <= 'z') {
        PlayActionSound(Insert(key));
    }
    if (key >= '0' && key <= '9') {
        PlayActionSound(Insert(key));
    }
    switch (key) {
    case ' ':
    case '!':
    case '"':
    case '%':
    case '\'':
    case '(':
    case ')':
    case '+':
    case ',':
    case '-':
    case '.':
    case '/':
    case ':':
    case ';':
    case '=':
    case '?':
    case '@':
    case '_':
    case '~':
        PlayActionSound(Insert(key));
        break;
    case 8:
        PlayActionSound(Backspace());
        break;
    case 27:
        ui->SoundPlay(VIUISOUND_BACK);
        parent->OnMessage(this, 0x104, 0, 0);
        break;
    case 13:
        if (multiline) {
            PlayActionSound(Insert('\n'));
        } else {
            parent->OnMessage(this, 0x103, param1, param2);
        }
        break;
    case 4:
        parent->OnMessage(this, 0x103, param1, param2);
        break;
    case 17:
        ResetBlink();
        PlayActionSound(SetCaretOffset(CaretOffset() - 1));
        break;
    case 18:
        ResetBlink();
        PlayActionSound(SetCaretOffset(CaretOffset() + 1));
        break;
    case 19:
        PlayActionSound(MoveCaretUp());
        break;
    case 20:
        PlayActionSound(MoveCaretDown());
        break;
    case 142:
        if (sCompactKeyboard)
            break;
        ui->SoundPlay(VIUISOUND_KEY);
        shifted = 1;
        break;
    case 141:
        if (sCompactKeyboard)
            break;
        if (multiline) {
            PlayActionSound(Insert('\n'));
        }
        break;
    case 146:
        VIWnd::OnKeyDown(146);
        break;
    case 136:
        if (sCompactKeyboard)
            break;
        MoveCursor(-1, 0);
        pressed = key;
        repeatDelay = 0.45f;
        break;
    case 137:
        if (sCompactKeyboard)
            break;
        MoveCursor(1, 0);
        pressed = key;
        repeatDelay = 0.45f;
        break;
    case 138:
        if (sCompactKeyboard)
            break;
        MoveCursor(0, -1);
        pressed = key;
        repeatDelay = 0.45f;
        break;
    case 139:
        if (sCompactKeyboard)
            break;
        MoveCursor(0, 1);
        pressed = key;
        repeatDelay = 0.45f;
        break;
    case 143:
        ui->SoundPlay(VIUISOUND_KEY);
        parent->OnMessage(this, 0x103, param1, param2);
        break;
    case 132:
        if (sCompactKeyboard)
            break;
        PlayActionSound(Insert(' '));
        break;
    case 133:
        if (sCompactKeyboard)
            break;
        if (*text == 0) {
            ui->SoundPlay(VIUISOUND_NO);
        } else {
            PlayActionSound(Backspace());
        }
        break;
    case 135:
        ui->SoundPlay(VIUISOUND_BACK);
        parent->OnMessage(this, 0x104, 0, 0);
        break;
    case 134: {
        if (sCompactKeyboard == 1)
            break;
        struck = cursor;
        struckLight = 1.0f;
        char c[2];
        c[1] = 0;
        c[0] = sKeyMap[cursor.y][cursor.x];
        switch (c[0]) {
        case 1:
            PlayActionSound(Backspace());
            break;
        case 2:
            PlayActionSound(Insert(' '));
            break;
        case 3:
            ui->SoundPlay(VIUISOUND_KEY);
            capsLock = 1 - capsLock;
            break;
        case 5:
            ui->SoundPlay(VIUISOUND_KEY);
            parent->OnMessage(this, 0x103, param1, param2);
            break;
        case 6:
            PlayActionSound(Insert('\n'));
            break;
        case 7:
            MoveCaretUp();
            break;
        case 8:
            MoveCaretDown();
            break;
        case 9:
            ResetBlink();
            SetCaretOffset(CaretOffset() - 1);
            break;
        case 10:
            ResetBlink();
            SetCaretOffset(CaretOffset() + 1);
            break;
        case 11:
            PlayActionSound(Insert('-'));
            break;
        case 12:
            PlayActionSound(Insert('~'));
            break;
        case 13:
            PlayActionSound(Insert(','));
            break;
        case 14:
            PlayActionSound(Insert('"'));
            break;
        case 15:
            PlayActionSound(Insert('_'));
            break;
        case 16:
            PlayActionSound(Insert('\''));
            break;
        default:
            if (c[0] >= 'A' && c[0] <= 'Z') {
                if ((!upper && !shifted && !capsLock) || (capsLock == 1 && (upper == 1 || shifted == 1)))
                    c[0] += 32;
            }
            PlayActionSound(Insert(c[0]));
            break;
        }
        break;
    }
    }
}
