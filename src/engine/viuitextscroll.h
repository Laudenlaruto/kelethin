// VIUITextScroll: a line of text that moves when it is wider than its window (srs/VIUITextScroll).
#ifndef VIUITEXTSCROLL_H
#define VIUITEXTSCROLL_H

#include "viuiwindow.h"

enum VIScrollStyle { SCROLL_ONE_WAY, SCROLL_BOTH_WAYS };

class VIUITextScroll : public VIUIWindow {
public:
    VIUITextScroll();
    ~VIUITextScroll();
    int Init(VIUI *newUi, const VIVect2I &middle, int width, int flags, VIScrollStyle newStyle);
    int Reset();
    void SetOn(int newOn);
    int TextScroll(const unsigned short *text, VIUICOLOR color, int flags);
    int TextScroll(const unsigned short *text, const VIColor32F &color, int flags);
    void Turn(int frames, int to) { direction = to; wait = frames; }

    VIScrollStyle style;        // 0x170
    int offset;                 // 0x174
    int direction;              // 0x178
    int wait;                   // 0x17C: frames until it turns
    int visibleWidth;           // 0x180
    int on;                     // 0x184
};

#endif
