// VIWnd input forwarding to the parent window.
#include "viwndmcerr.h"

void VIWnd::OnKeyDown(int key)
{
    if (this == &sWndMcErr) {
        sWndMcErr.OnKeyDown(key);
        return;
    }
    if (parent)
        parent->OnKeyDown(key);
}

void VIWnd::OnKeyUp(int key)
{
    if (this == &sWndMcErr) {
        sWndMcErr.OnKeyUp(key);
        return;
    }
    if (parent)
        parent->OnKeyUp(key);
}

void VIWnd::OnMessage(VIWnd *from, int message, ptrint a, ptrint b)
{
    if (this == &sWndMcErr) {
        sWndMcErr.OnMessage(from, message, a, b);
        return;
    }
    if (parent)
        parent->OnMessage(from, message, a, b);
}
