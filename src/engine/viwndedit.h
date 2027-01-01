// VIWndEdit: the window with the keyboard on the screen and the text that is written with it.
#ifndef VIWNDEDIT_H
#define VIWNDEDIT_H

#pragma interface

#include "viwnd.h"
#include "viui.h"
#include "vitimer.h"

class VIWndEdit : public VIWnd {
public:
    struct Line {
        const unsigned short *start;    // 0x00
        short length;           // 0x04
        short newline;          // 0x06: the line ends with one
    };

    VIWndEdit();
    virtual ~VIWndEdit();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    void SetMaxTextLen(int length);
    void SetDisplayRows(int rows);
    void EnableCr(int enable);
    int IsCrEnabled();
    void EnableSp(int enable);
    int IsSpEnabled();
    void SetTitle(const char *text);
    void SetTitle(const unsigned short *text);
    void SetText(const char *text);
    void SetText(const unsigned short *text);
    void ClearText();
    void SetCenter(const VIVect2I &center);
    bool Next();
    bool Prev();
    int Insert(unsigned short c);
    int Backspace();
    void ComputeTextRows();
    int CaretOffset();
    bool SetCaretOffset(int offset);
    int GetCaretPos(VIVect2I *position);
    bool MoveCaretUp();
    bool MoveCaretDown();
    void MoveCursor(int x, int y);
    void PlayActionSound(bool ok);

    float Fade() const { return fade; }
    void SetLeftTop(const VIVect2I &position) { leftTop = position; }
    unsigned short *GetText() { return text; }
    void SetParam1(int a) { param1 = a; }
    void SetParam2(int a) { param2 = a; }
    void SetMode(int mode) { hidden = mode; }
    void ClearParams() { param1 = 0; param2 = 0; }
    VIVect2I UL() const { return leftTop; }
    VIVect2I LR() const { return leftTop + size; }
    void ResetBlink() { blinkTime = VITimer::GetTime(); }

    int param1;                 // 0x024: with the text in the message to the parent
    int param2;                 // 0x028
    int upper;                  // 0x02C
    int shifted;                // 0x030
    int capsLock;               // 0x034
    VIVect2I leftTop;           // 0x038
    VIVect2I size;              // 0x040
    unsigned short title[128];  // 0x048
    VIVect2I cursor;            // 0x148
    VIVect2I oldCursor;         // 0x150
    VIVect2I struck;            // 0x158
    float struckLight;          // 0x160
    float cursorLight;          // 0x164
    float fade;                 // 0x168
    float blink;                // 0x16C
    int blinkOn;                // 0x170
    long keyTime;               // 0x178
    int pressed;                // 0x180
    float repeatDelay;          // 0x184
    int displayRows;            // 0x188
    int hidden;                 // 0x18C: a password
    int topRow;                 // 0x190
    int caret;                  // 0x194
    int selection;              // 0x198
    int unknown19C;
    long blinkTime;             // 0x1A0
    unsigned short *text;       // 0x1A8
    int maxLength;              // 0x1AC
    Line *lines;                // 0x1B0
    int lineCount;              // 0x1B4
    int multiline;              // 0x1B8: the return key makes a new line
    int spaces;                 // 0x1BC
};

#ifdef VIWNDEDIT_INLINE_SOUND   // viwndedit_move.cpp and viwndedit_text.cpp: retail expands it there
inline void VIWndEdit::PlayActionSound(bool ok)
{
    UI()->SoundPlay(ok ? VIUISOUND_KEY : VIUISOUND_NO);
}
#endif

#ifdef VIWNDEDIT_INLINE_CARET   // viwndedit_move.cpp: retail expands them there
inline int VIWndEdit::CaretOffset()
{
    return caret;
}

// The cell of the text the caret stands on.
inline int VIWndEdit::GetCaretPos(VIVect2I *position)
{
    int start = 0;
    for (int i = 0; i < lineCount; i++) {
        if (CaretOffset() <= start + lines[i].length) {
            if (lines[i].newline && CaretOffset() - start == lines[i].length) {
                position->x = 0;
                position->y = i + 1;
            } else {
                position->x = CaretOffset() - start;
                position->y = i;
            }
            return 0;
        }
        start += lines[i].length;
    }
    return -1;
}
#endif

#endif
