// VIGUIDialog: the message box above the pages.
#ifndef VIGUIDIALOG_H
#define VIGUIDIALOG_H

#pragma interface

#include "viguipage.h"
#include "viuiwindow.h"

class VIGUIDialog : public VIGUIPage {
public:
    VIGUIDialog();
    virtual ~VIGUIDialog();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);
    void Init(VIWndGenericRenderer *newRenderer, int width, int height);
    void Render();
    void SetText(const char *newText, bool newWaiting);
    void SetText(const unsigned short *newText, bool newWaiting);
    void SetText(int row, bool newWaiting);     // a row of the table of texts
    void Show(const char *title, const char *newAction);
    void Show(const unsigned short *title, const char *newAction);
    void Hide();
    int IsOpen();
    void Lock();
    void UnLock();

    VIUIWindow window;          // 0x080
    unsigned short text[1024];  // 0x1F0
    char action[1024];          // 0x9F0: what the renderer is told when it is confirmed
    int question;               // 0xDF0: locked; it can only be cancelled
    int lines;                  // 0xDF4
    int scroll;                 // 0xDF8
    int unknownDFC;
    int waiting;                // 0xE00: one to three dots behind the text
    int ticks;                  // 0xE04
};

#endif
