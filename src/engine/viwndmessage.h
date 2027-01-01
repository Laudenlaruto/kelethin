// VIWndMessage: a text in a window with one or two answers below it. VIWndReadMessage: a long text that scrolls.
#ifndef VIWNDMESSAGE_H
#define VIWNDMESSAGE_H

#pragma interface

#include "viwnd.h"
#include "viuiwindow.h"

enum VIMESSAGEPROMPT { VIMESSAGEPROMPT_NONE, VIMESSAGEPROMPT_1, VIMESSAGEPROMPT_2 };

class VIWndMessage : public VIWnd {
public:
    VIWndMessage();
    virtual ~VIWndMessage();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init();
    void Free();
    void Setup(const char *title, const char *text, VIMESSAGEPROMPT prompt, const VIVect2I &at, int width);
    void Setup(const char *title, const unsigned short *text, VIMESSAGEPROMPT prompt, const VIVect2I &at, int width);
    void Setup(const unsigned short *title, const unsigned short *text, VIMESSAGEPROMPT prompt, const VIVect2I &at, int width);
    const unsigned short *PromptText(const unsigned short *text, int marked);
    int Selection() const { return selection; }

    VIUIWindow window;          // 0x028
    unsigned short title[32];   // 0x198
    unsigned short text[256];   // 0x1D8
    int selection;              // 0x3D8: the answer
    VIVect2I at;                // 0x3DC
    int width;                  // 0x3E4
    int rows;                   // 0x3E8
    VIMESSAGEPROMPT prompt;     // 0x3EC
    unsigned short promptText[64];  // 0x3F0
};

class VIWndReadMessage : public VIWnd {
public:
    VIWndReadMessage();
    virtual ~VIWndReadMessage();
    virtual void OnDrawSelf();
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init();
    void Clear();
    const unsigned short *Message() const;
    void SetMessage(const unsigned short *text);
    void AppendMessage(const unsigned short *text);
    void Prev();
    void Next();

    VIUIWindow window;          // 0x0028
    int unknown198;
    unsigned short text[8192];  // 0x019C
    int rows;                   // 0x419C
    int topRow;                 // 0x41A0
    int changed;                // 0x41A4: the rows have to be counted again
};

#endif
