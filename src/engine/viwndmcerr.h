// VIWndMcErr: the one window for errors of the memory card (sWndMcErr). The numbers of the screens are the game's.
#ifndef VIWNDMCERR_H
#define VIWNDMCERR_H

#include "viwnd.h"
#include "viuiwindow.h"
#include "vipad.h"

class VIWndMcErr : public VIWnd {
public:
    VIWndMcErr();
    virtual ~VIWndMcErr();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init();
    void Free();
    void GotoScreen(int next);
    void ExitMcErr(int newResult);
    void DrawPrompt(int line, const unsigned short *left, const unsigned short *right);
    int ProcessScreen(int action, int key, int c);      // action: 0 to draw, 3 a key goes down, 4 up
    int ProcessScreen04(int action, int key, int c);
    int ProcessScreen10(int action, int key, int c);
    int ProcessScreen11(int action, int key, int c);
    int ProcessScreen12(int action, int key, int c);
    int ProcessScreen15(int action, int key, int c);
    int ProcessScreen16(int action, int key, int c);
    int ProcessScreen17(int action, int key, int c);
    int ProcessScreen20(int action, int key, int c);
    int ProcessScreen25(int action, int key, int c);
    int ProcessScreen30(int action, int key, int c);
    int ProcessScreen50(int action, int key, int c);
    int ProcessScreen52(int action, int key, int c);
    int ProcessScreen54(int action, int key, int c);
    int ProcessScreen60(int action, int key, int c);
    int ProcessScreen61(int action, int key, int c);
    int ProcessScreen62(int action, int key, int c);
    int ProcessScreen63(int action, int key, int c);
    int ProcessScreen64(int action, int key, int c);

    VIUIWindow window;          // 0x028
    int answer;                 // 0x198
    int mScreen;                // 0x19C: the name is the game's (its messages)
    int drawn;                  // 0x1A0: how often
    VIVect2I position;          // 0x1A4
    VIWnd *caller;              // 0x1AC: gets the focus back
    int mode;                   // 0x1B0
    int result;                 // 0x1B4
    VIConsolePad last;          // 0x1B8
};

extern VIWndMcErr sWndMcErr;
extern int mcErrOn;

#endif
