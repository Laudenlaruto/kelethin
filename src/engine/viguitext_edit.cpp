// VIGUIText: a text that opens the field to edit it, and takes what was typed there.
#include "vistation.h"
#include "viguitext.h"

extern "C" int sprintf(char *to, const char *format, ...);

static inline void Focus(VIStation *station, VIWnd *wnd)
{
    station->current = wnd;
    station->windows.SetFocus(wnd, true);
}

int VIGUIText::OnKeyDown(int key)
{
    if (!renderer)
        return 0;
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    if (!station)
        return 0;
    if (key == 13 || key == 134) {
        VIWndEdit *edit = renderer->child;
        if (!edit)
            return 0;
        if (!model)
            return 0;
        const char *text = Strings()->GetString();
        if (password)
            edit->hidden = 1;
        else
            edit->hidden = 0;
        if (maxChars > 0)
            edit->SetMaxTextLen(maxChars);
        else
            edit->SetMaxTextLen(128);
        const char *title = label.GetString();
        if (title && *title)
            edit->SetTitle(title);
        else
            edit->SetTitle("");
        if (text)
            edit->SetText(text);
        Focus(station, edit);
        edit->visible = 1;
    }
    return 0;
}

int VIGUIText::HandleEvent(VIWnd *from, int message, ptrint value, ptrint extra)
{
    if (!renderer)
        return 0;
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    if (!station)
        return 0;
    VIWndEdit *edit = renderer->child;
    if (!edit)
        return 0;
    VIGUIStringDataModel *strings = Strings();
    if (!strings)
        return 0;
    switch (message) {
    case 260:
        if (from == edit && edit) {
            edit->visible = 0;
            Focus(station, renderer);
        }
        break;
    case 259: {
        char text[1024];
        char action[256];
        edit->visible = 0;
        VIString::str16to8(text, sizeof(text), edit->text);
        strings->SetString(text);
        Focus(station, renderer);
        sprintf(action, "EditAccept:%s", name);
        renderer->ActionOccured(action);
        break;
    }
    }
    return 1;
}
