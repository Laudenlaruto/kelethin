// VIWndEula: the licence text in lines, which the player has to accept.
#ifndef VIWNDEULA_H
#define VIWNDEULA_H

#pragma interface

#include "viwndmessage.h"

class VIWndEula : public VIWnd {
public:
    struct Line {
        const unsigned short *start;    // 0x00
        short length;           // 0x04
        short newline;          // 0x06
    };

    VIWndEula();
    virtual ~VIWndEula();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init();
    void Free();
    void SetText(const unsigned short *newText, int length);
    void ComputeTextRows();
    void Up();
    void Down();

    VIUIWindow window;          // 0x0028
    VIWndMessage message;       // 0x0198
    int accept;                 // 0x0608
    int changed;                // 0x060C
    unsigned short *text;       // 0x0610
    int topRow;                 // 0x0614
    Line lines[1024];           // 0x0618
    int lineCount;              // 0x2618
    int repeatDelay;            // 0x261C: frames
    int repeatDirection;        // 0x2620
    int answered;               // 0x2624
};

#endif
