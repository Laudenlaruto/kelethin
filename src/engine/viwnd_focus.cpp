// VIWnd: drawing itself and its children, and the focus.
#include "../ptrint.h"
#include "viwndmcerr.h"

extern "C" int scePrintf(const char *format, ...);

extern VIWndMcErr sWndMcErr;
extern int mcErrOn;

void VIWnd::OnDraw()
{
    if (this == &sWndMcErr)
        ((VIWndMcErr *)this)->VIWndMcErr::OnDrawSelf();
    else
        OnDrawSelf();
    for (int i = children.Begin(); i != children.End(); i = children.Next(i)) {
        VIWnd *child = children[i];
        if (child->visible)
            child->OnDraw();
    }
}

void VIWnd::SetFocus(VIWnd *wnd, bool now)
{
    scePrintf("VIWnd :: SetFocus (this = %d, Window = %d, mFocus = %d)\n", this, wnd, mFocus);
    if (now) {
        if (mFocus) {
            scePrintf("Calling OnMessage for mFocus = %d, Window = %d\n", mFocus, wnd);
            mFocus->OnMessage(mFocus, 295, (ptrint)mFocus, (ptrint)wnd);
        }
        if (wnd) {
            scePrintf("Calling OnMessage for Window = %d\n", wnd);
            if (!mcErrOn) {
                wnd->OnMessage(mFocus, 295, (ptrint)mFocus, (ptrint)wnd);
            } else {
                scePrintf("\tWindow = %d, sWndMcErr = %d\n", wnd, &sWndMcErr);
                sWndMcErr.VIWndMcErr::OnMessage(mFocus, 295, (ptrint)mFocus, (ptrint)wnd);
                wnd = &sWndMcErr;
            }
        }
    }
    mFocus = wnd;
}
