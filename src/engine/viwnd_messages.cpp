// Windows that open their frame when they get the focus: VIWndEula, VIWndMessage, VIWndMcErr.
#include "viwndeula.h"
#include "viwndmcerr.h"

extern "C" int scePrintf(const char *format, ...);

void VIWndEula::OnMessage(VIWnd *wnd, int message, ptrint a, ptrint b)
{
    VIWndEula *focus = (VIWndEula *)b;
    if (message == 295 && focus == this) {
        focus->window.Close(true);
        VIUI *ui = mUI;
        focus->window.Init(ui, VIVect2I(0, 0), VIVect2I(320, 224), 600, 18, 0);
        focus->window.SetTitle(mUI->strings.GetString(1596, mUI->language));
        focus->window.Open(false);
        focus->answered = 0;
        focus->accept = 0;
    }
}

void VIWndMessage::OnMessage(VIWnd *wnd, int message, ptrint a, ptrint b)
{
    VIWndMessage *focus = (VIWndMessage *)b;
    if (message == 295) {
        if (focus == this) {
            focus->window.Close(true);
            focus->window.Init(mUI, VIVect2I(0, 0), focus->at, focus->width, focus->rows, 0);
            focus->window.Open(false);
            focus->window.SetTitle(focus->window.T(focus->title));
            if (focus->prompt == 0)
                focus->selection = 0;
            else
                focus->selection = 1;
        }
    } else {
        VIWnd::OnMessage(wnd, message, a, b);
    }
}

void VIWndMcErr::OnMessage(VIWnd *wnd, int message, ptrint a, ptrint b)
{
    scePrintf("VIWndMcErr::OnMessage (From = %d, MessageId = %d, Param1 = %d, Param2 = %d)\n", wnd, message, a, b);
    if (message == 295) {
        scePrintf("VIWndMcErr::OnMessage VIWND_CHANGEFOCUS\n");
        if ((VIWnd *)b == this) {
            scePrintf("VIWndMcErr::OnMessage VIWND_CHANGEFOCUS Gained new focus\n");
            window.Close(true);
            VIUI *ui = mUI;
            window.Init(ui, VIVect2I(0, 0), VIVect2I(320, 246), 380, 7, 0);
            window.Open(false);
        }
        if ((VIWnd *)a == this)
            scePrintf("VIWndMcErr::OnMessage VIWND_CHANGEFOCUS Lost focus\n");
    } else {
        scePrintf("VIWndMcErr::OnMessage Default\n");
    }
}
