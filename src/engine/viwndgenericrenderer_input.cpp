// VIWndGenericRenderer: going back a page, the text field, and checking what the player wrote.
#include "vistation.h"

extern "C" {
char *__wrap_strdup(const char *s);
void free(void *p);
char *strtok(char *s, const char *separators);
char *strstr(const char *s, const char *wanted);
int atoi(const char *s);
int printf(const char *format, ...);
float sinf(float x);
}

void VIWndGenericRenderer::GoBack()
{
    if (pages.Size() >= 2 && page) {
        ptrint i = pages.Begin();
        if (i != pages.End()) {
            i = pages.Erase(i);
            delete page;
            if (i == pages.End())
                page = 0;
            else
                page = pages[i];
        }
    }
}

static int IsAddressCharacter(char c)
{
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')
        return 1;
    return 0;
}

// 0: good, 1: a bad character, 2: no @, 3: no dot, 4: a dot at the end.
int ValidateEmailAddress(const char *address)
{
    if (!*address)
        return 0;
    int at = 0;
    int dot = 0;
    for (; *address; address++) {
        if (!IsAddressCharacter(*address) && *address != '.' && *address != '-' && *address != '+' && *address != '@')
            return 1;
        if (*address == '@')
            at = 1;
        if (*address == '.') {
            if (address[1] == 0)
                return 4;
            dot = 1;
        }
    }
    if (!at)
        return 2;
    if (!dot)
        return 3;
    return 0;
}

void VIWndGenericRenderer::ForceDisconnect()
{
    VIStation *station = (VIStation *)GetAppPtr();
    station->StopEula();
    child->visible = 0;
    station->current = this;
    station->windows.SetFocus(this, true);
    printf("Network disconnected\n");
    dialog->SetText(mUI->strings.GetString(1395, mUI->language), false);
    dialog->Show(mUI->strings.GetString(1306, mUI->language), "DisconnectConfirmed");
}

// Lines of a name, a colon and a port; # starts a comment.
void VIWndGenericRenderer::ParseHostsBuffer(const char *buffer)
{
    if (buffer) {
        char *copy = __wrap_strdup(buffer);
        if (copy) {
            for (char *line = strtok(copy, "\r\n"); line; line = strtok(0, "\r\n")) {
                if (*line == '#')
                    continue;
                char *colon = strstr(line, ":");
                if (!colon)
                    break;
                *colon = 0;
                int port = atoi(colon + 1);
                if (port > 0)
                    printf("Adding %s:%i\n", line, port);
            }
            free(copy);
        }
    }
}

static int IsLetter(char c)
{
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))
        return 1;
    return 0;
}

static int IsDigit(char c)
{
    return c >= '0' && c <= '9';
}

// At least a letter or a digit; the label takes the color otherwise.
bool VIWndGenericRenderer::ValidateString(VIGUIPage *page, const char *text, const char *const label, VIColor32F color)
{
    if (!page || !text)
        return false;
    int letters = 0;
    int digits = 0;
    for (int i = 0; text[i]; i++) {
        if (IsLetter(text[i]))
            letters++;
        else if (IsDigit(text[i]))
            digits++;
    }
    if (!letters && !digits) {
        if (label)
            page->SetLabelTextColor(label, color);
        return false;
    }
    return true;
}

void VIWndGenericRenderer::OnKeyUp(int key)
{
    if (returnCode)
        return;
    if (!page)
        return;
    if (dialog && dialog->IsOpen())
        dialog->OnKeyUp(key);
    else if (editOwner)
        edit.OnKeyUp(key);
    else
        page->OnKeyUp(key);
}

void VIWndGenericRenderer::DrawTick(VIUI *ui, VIVect2I at)
{
    float phase = (VITimer::GetTime() - tickStart) * 0.01f;
    if (phase > 6.2831853f)
        phase -= 6.2831853f;
    ui->BlitEx((VIUITexId)89, at, (VIAlphaBlendMode)3, sinf(phase + 1.5707963f) * 0.5f + 0.5f, 0);
}

int VIWndGenericRenderer::BeginEdit(VIWnd *owner, const unsigned short *title, const unsigned short *text, int length, int secret)
{
    VIWndEdit *field = &edit;
    if (editOwner)
        return -1;
    editOwner = owner;
    owner->AddChild(field);
    field->SetCenter(VIVect2I(320, 224));
    field->SetMaxTextLen(length);
    field->SetTitle(title);
    field->SetDisplayRows(1);
    field->SetText(text);
    field->hidden = secret != 0;
    field->visible = 1;
    return 0;
}
