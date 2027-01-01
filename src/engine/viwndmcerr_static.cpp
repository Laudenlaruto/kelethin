// VIWndMcErr: the one window for errors of the memory card, and the functions that show it.
#include "../ptrint.h"
#include "vigameoptions.h"
#include "viwndmcerr.h"
#include "vitimer.h"

extern "C" {
void scePrintf(const char *format, ...);
void *memset(void *p, int c, __SIZE_TYPE__ size);
int printf(const char *format, ...);
}

int VIMemCardStatus(int *room);
int VIMemCardIsPrepared();
int VIMemCardFormat();
int VIMemCardPrepare(int room);
int VIMemCardPadAsync(int size);
int VIMemCardAsyncIdle();
const char *VIMemCardProductId();

VIGameOptions *VIGetGameOptions();
int VIMemCardWriteFile(const char *name, const void *data, int size);
int VIIsMcSameSession();
void VISetMcSessionId(unsigned long id);

VIWndMcErr sWndMcErr;
extern int mcErrOn;

VIWndMcErr::VIWndMcErr()
{
    scePrintf("VIWndMcErr::VIWndMcErr\n");
}

VIWndMcErr::~VIWndMcErr()
{
    scePrintf("VIWndMcErr::~VIWndMcErr\n");
}

void VIWndMcErr::GotoScreen(int next)
{
    scePrintf("VIWndMcErr::GotoScreen %d\n", next);
    mScreen = next;
    drawn = 0;
    answer = 0;
}

void VIWndMcErr::ExitMcErr(int newResult)
{
    scePrintf("VIWndMcErr::ExitMcErr(Rval = %d)\n", newResult);
    if (caller) {
        caller->OnMessage(this, 4354, 0, 0);
        caller->OnMessage(this, 4358, newResult, 0);
    } else {
        result = newResult;
    }
}

VIWndMcErr *McErrWnd()
{
    return &sWndMcErr;
}

int McErrSyncSet(const VIVect2I &position, int screen)
{
    scePrintf("McErrSyncSet (InitialScreen = %d)\n", screen);
    sWndMcErr.position = position;
    sWndMcErr.caller = 0;
    sWndMcErr.result = 0;
    sWndMcErr.GotoScreen(screen);
    memset(&sWndMcErr.last, 0, sizeof(sWndMcErr.last));
    return 0;
}

int McErr(VIWnd *parent, const VIVect2I &position, int screen)
{
    scePrintf("McErr (sWndMcErr = %d, Parent = %d, InitialScreen = %d)\n", &sWndMcErr, parent, screen);
    sWndMcErr.mScreen = screen;
    sWndMcErr.position = position;
    sWndMcErr.caller = parent;
    sWndMcErr.mode = 0;
    parent->OnMessage(&sWndMcErr, 4352, (ptrint)&sWndMcErr, 0);
    mcErrOn = 1;
    parent->OnMessage(&sWndMcErr, 4356, (ptrint)&sWndMcErr, 0);
    mcErrOn = 0;
    sWndMcErr.GotoScreen(screen);
    return 0;
}

void McErrSetMode(int mode)
{
    scePrintf("McErrSetMode (Mode = %d)\n", mode);
    sWndMcErr.mode = mode;
}

int VIWndMcErr::ProcessScreen04(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen04(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    if (action == 0) {
        int lines = window.CountLines(ui->strings.GetString(951, ui->language), 460);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 500, lines, 0);
        window.Open(true);
        ui->Begin2D();
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(951, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        if (++drawn == 40) {
            switch (VIMemCardStatus(0)) {
            case 0:
            case 3:
                ExitMcErr(1);
                break;
            case 1:
                if (mode == 1)
                    GotoScreen(12);
                else
                    GotoScreen(10);
                break;
            case 2:
            case 4:
                if (mode == 1)
                    GotoScreen(17);
                else
                    GotoScreen(11);
                break;
            case 5:
                if (mode == 1)
                    GotoScreen(12);
                else
                    GotoScreen(10);
                break;
            }
        }
        ui->End2D();
    }
    return 0;
}

int VIWndMcErr::ProcessScreen10(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen10(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    switch (action) {
    case 0: {
        int lines = window.CountLines(ui->strings.GetString(962, ui->language), 510);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 550, lines + 2, 0);
        window.Open(true);
        ui->Begin2D();
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(962, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(786, VIWnd::mUI->language), 0);
        ui->End2D();
        break;
    }
    case 3:
        if (key == 134) {
            int status = VIMemCardStatus(0);
            if (status == 1 || status == 5)
                GotoScreen(15);
            else
                GotoScreen(4);
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen11(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen11(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    switch (action) {
    case 0: {
        int lines = window.CountLines(ui->strings.GetString(963, ui->language), 510);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 550, lines + 2, 0);
        window.Open(true);
        ui->Begin2D();
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(963, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(786, VIWnd::mUI->language), 0);
        ui->End2D();
        break;
    }
    case 3:
        if (key == 134) {
            switch (VIMemCardStatus(0)) {
            case 0:
            case 3:
                if (VIIsMcSameSession() == 1)
                    ExitMcErr(1);
                else
                    GotoScreen(16);
                break;
            case 2:
            case 4:
                GotoScreen(16);
                break;
            default:
                GotoScreen(4);
                break;
            }
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen12(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen12(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    unsigned short text[1024];
    const unsigned short *first = ui->strings.GetString(1611, ui->language);
    const unsigned short *second = ui->strings.GetString(1613, ui->language);
    VIString::snprintf16(text, sizeof(text), "%S %S", first, second);
    switch (action) {
    case 0: {
        int lines = window.CountLines(text, 510);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 550, lines + 2, 0);
        window.Open(true);
        ui->Begin2D();
        drawn++;
        if (drawn == 1)
            answer = 1;
        window.Draw();
        window.TextBox(text, 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(21, VIWnd::mUI->language), VIWnd::mUI->strings.GetString(22, VIWnd::mUI->language));
        ui->End2D();
        break;
    }
    case 3:
        switch (key) {
        case 134:
            if (!answer)
                ExitMcErr(0);
            else
                GotoScreen(4);
            break;
        case 136:
            answer = 0;
            break;
        case 137:
            answer = 1;
            break;
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen15(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen15(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    switch (action) {
    case 0: {
        int lines = window.CountLines(ui->strings.GetString(955, ui->language), 510);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 550, lines + 2, 0);
        window.Open(true);
        ui->Begin2D();
        drawn++;
        if (drawn == 1)
            answer = 1;
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(955, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(969, VIWnd::mUI->language), VIWnd::mUI->strings.GetString(896, VIWnd::mUI->language));
        ui->End2D();
        break;
    }
    case 3:
        switch (key) {
        case 134:
            if (!answer)
                ExitMcErr(3);
            else
                GotoScreen(4);
            break;
        case 136:
            answer = 0;
            break;
        case 137:
            answer = 1;
            break;
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen16(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen16(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    switch (action) {
    case 0: {
        int lines = window.CountLines(ui->strings.GetString(970, ui->language), 510);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 550, lines + 2, 0);
        window.Open(true);
        ui->Begin2D();
        drawn++;
        if (drawn == 1)
            answer = 1;
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(970, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(969, VIWnd::mUI->language), VIWnd::mUI->strings.GetString(896, VIWnd::mUI->language));
        ui->End2D();
        break;
    }
    case 3:
        switch (key) {
        case 134:
            if (!answer)
                ExitMcErr(3);
            else
                GotoScreen(4);
            break;
        case 136:
            answer = 0;
            break;
        case 137:
            answer = 1;
            break;
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen17(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen17(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    unsigned short text[1024];
    const unsigned short *first = ui->strings.GetString(1612, ui->language);
    const unsigned short *second = ui->strings.GetString(1613, ui->language);
    VIString::snprintf16(text, sizeof(text), "%S %S", first, second);
    switch (action) {
    case 0: {
        int lines = window.CountLines(text, 510);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 550, lines + 2, 0);
        window.Open(true);
        ui->Begin2D();
        drawn++;
        if (drawn == 1)
            answer = 1;
        window.Draw();
        window.TextBox(text, 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(21, VIWnd::mUI->language), VIWnd::mUI->strings.GetString(22, VIWnd::mUI->language));
        ui->End2D();
        break;
    }
    case 3:
        switch (key) {
        case 134:
            if (!answer)
                ExitMcErr(0);
            else
                GotoScreen(4);
            break;
        case 136:
            answer = 0;
            break;
        case 137:
            answer = 1;
            break;
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen20(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen20(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    unsigned short text[1024];
    const unsigned short *first = ui->strings.GetString(1626, ui->language);
    const unsigned short *second = ui->strings.GetString(957, ui->language);
    VIString::snprintf16(text, sizeof(text), "%S\n\n%S", first, second);
    switch (action) {
    case 0: {
        int lines = window.CountLines(text, 430);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 470, lines + 2, 0);
        ui->Begin2D();
        window.Draw();
        window.TextBox(text, 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(786, VIWnd::mUI->language), 0);
        ui->End2D();
        break;
    }
    case 3:
        if (key == 134) {
            GotoScreen(30);
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen25(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen25(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    switch (action) {
    case 0: {
        int lines = window.CountLines(ui->strings.GetString(961, ui->language), 510);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 550, lines + 2, 0);
        ui->Begin2D();
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(961, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(786, VIWnd::mUI->language), 0);
        ui->End2D();
        break;
    }
    case 3:
        if (key == 134) {
            GotoScreen(30);
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen30(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen30(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    if (action == 0) {
        int lines = window.CountLines(ui->strings.GetString(951, ui->language), 460);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 500, lines, 0);
        ui->Begin2D();
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(951, VIWnd::mUI->language), 20, 0, window.Width() - 40, 256, (VIUICOLOR)0, 8);
        if (++drawn == 75) {
            int room;
            switch (VIMemCardStatus(&room)) {
            case 0:
            case 3:
                if (VIMemCardIsPrepared() == 1)
                    GotoScreen(63);
                else if (room < 3000)
                    GotoScreen(60);
                else
                    GotoScreen(61);
                break;
            case 2:
            case 4:
                printf("NOT FORMATTED\n");
                GotoScreen(50);
                break;
            case 1:
            case 5:
                GotoScreen(20);
                break;
            }
        }
        ui->End2D();
    }
    return 0;
}

int VIWndMcErr::ProcessScreen50(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen50(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    switch (action) {
    case 0: {
        int lines = window.CountLines(ui->strings.GetString(964, ui->language), 310);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 350, lines + 2, 0);
        ui->Begin2D();
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(964, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        if (drawn == 0)
            answer = 1;
        drawn++;
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(786, VIWnd::mUI->language), 0);
        ui->End2D();
        break;
    }
    case 3:
        if (key == 134) {
            ExitMcErr(0);
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen52(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen52(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    if (action == 0) {
        int lines = window.CountLines(ui->strings.GetString(959, ui->language), 540);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 580, lines, 0);
        ui->Begin2D();
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(959, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        if (++drawn == 10) {
            if (VIMemCardFormat() < 0)
                GotoScreen(54);
            else
                ExitMcErr(1);
        }
        ui->End2D();
    }
    return 0;
}

int VIWndMcErr::ProcessScreen54(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen54(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    switch (action) {
    case 0: {
        int lines = window.CountLines(ui->strings.GetString(958, ui->language), 310);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 350, lines + 2, 0);
        ui->Begin2D();
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(958, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(786, VIWnd::mUI->language), 0);
        ui->End2D();
        break;
    }
    case 3:
        if (key == 134) {
            if (VIMemCardStatus(0) == 1)
                GotoScreen(20);
            else
                GotoScreen(30);
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen60(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen60(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    switch (action) {
    case 0: {
        int lines = window.CountLines(ui->strings.GetString(960, ui->language), 510);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 550, lines + 2, 0);
        ui->Begin2D();
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(960, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(786, VIWnd::mUI->language), VIWnd::mUI->strings.GetString(753, VIWnd::mUI->language));
        ui->End2D();
        break;
    }
    case 3:
        switch (key) {
        case 134:
            if (answer == 1 || VIMemCardStatus(0) == 1)
                GotoScreen(20);
            else
                GotoScreen(30);
            break;
        case 136:
            answer = 0;
            break;
        case 137:
            answer = 1;
            break;
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen61(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen61(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    unsigned short text[1024];
    const unsigned short *first = ui->strings.GetString(974, ui->language);
    const unsigned short *second = ui->strings.GetString(956, ui->language);
    const unsigned short *third = ui->strings.GetString(967, ui->language);
    VIString::snprintf16(text, sizeof(text), "%S\n\n%S\n\n%S", first, second, third);
    switch (action) {
    case 0: {
        int lines = window.CountLines(text, 510);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 550, lines + 2, 0);
        ui->Begin2D();
        window.Draw();
        window.TextBox(text, 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(21, VIWnd::mUI->language), VIWnd::mUI->strings.GetString(22, VIWnd::mUI->language));
        ui->End2D();
        break;
    }
    case 3:
        switch (key) {
        case 134:
            if (answer == 1)
                GotoScreen(20);
            else if (VIMemCardStatus(0) != 0)
                GotoScreen(30);
            else
                GotoScreen(62);
            break;
        case 136:
            answer = 0;
            break;
        case 137:
            answer = 1;
            break;
        }
        break;
    }
    return 0;
}

// The card is made ready for the game options, which takes a few pictures; then they are written.
static inline void prepareCard(VIWndMcErr &w)
{
    if (++w.drawn == 5) {
        if (VIMemCardStatus(0) != 0) {
            w.GotoScreen(64);
            return;
        }
        int room;
        VIMemCardStatus(&room);
        if (room < 3000) {
            w.GotoScreen(60);
            return;
        }
        if (VIMemCardPrepare(-1) < 0) {
            w.GotoScreen(64);
            return;
        }
        if (VIMemCardPadAsync(2996) < 0) {
            w.GotoScreen(64);
            return;
        }
    }
    if (w.drawn > 5) {
        switch (VIMemCardAsyncIdle()) {
        case -1:
            w.GotoScreen(64);
            break;
        case 0: {
            int turn = w.drawn % 20;
            break;
        }
        case 1:
            printf("FINISHED: %d\n", w.drawn);
            const char *text = "12345678";
            if (VIMemCardWriteFile(VIMemCardProductId(), text, 8) < 0)
                w.GotoScreen(64);
            else
                w.GotoScreen(63);
            if (VIGetGameOptions()->Save() < 0)
                w.GotoScreen(64);
            else
                w.GotoScreen(63);
            break;
        }
    }
}

int VIWndMcErr::ProcessScreen62(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen62(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    if (action == 0) {
        int lines = window.CountLines(ui->strings.GetString(968, ui->language), 510);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 550, lines + 1, 0);
        ui->Begin2D();
        window.Draw();
        prepareCard(*this);
        window.TextBox(VIWnd::mUI->strings.GetString(968, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        float part = drawn * (1.0f / 640.0f);
        part = GREATER(part, 0.0f);
        part = LESSER(part, 1.0f);
        window.DrawProgress(40, lines, window.Width() - 80, drawn > 5 ? part * 0.9f + 0.1f : 0.0f);
        ui->End2D();
    }
    return 0;
}

int VIWndMcErr::ProcessScreen63(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen63(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    unsigned short text[1024];
    const unsigned short *first = ui->strings.GetString(973, ui->language);
    const unsigned short *second = ui->strings.GetString(965, ui->language);
    VIString::snprintf16(text, sizeof(text), "%S\n\n%S", first, second);
    switch (action) {
    case 0: {
        int lines = window.CountLines(text, 510);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 550, lines + 2, 0);
        ui->Begin2D();
        drawn++;
        if (drawn == 1) {
            int room;
            unsigned long session;
            if (VIMemCardStatus(&room) == 0) {
                session = VITimer::GetTime() + room;
                VISetMcSessionId(session);
                printf("Writing session key (%ld) to memory card.\n", session);
                if (VIMemCardWriteFile("session.id", &session, sizeof(session)) < 0)
                    GotoScreen(64);
            } else {
                GotoScreen(64);
            }
        }
        window.Draw();
        window.TextBox(text, 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(786, VIWnd::mUI->language), 0);
        ui->End2D();
        break;
    }
    case 3:
        if (drawn >= 2 && key == 134)
            ExitMcErr(1);
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen64(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen64(Action = %d, Param1 = %d, Param2 = %d)\n", action, key, c);
    VIUI *ui = VIWnd::mUI;
    switch (action) {
    case 0: {
        int lines = window.CountLines(ui->strings.GetString(949, ui->language), 450);
        VIUI *owner = VIWnd::mUI;
        window.Init(owner, VIVect2I(0, 0), position, 490, lines + 2, 0);
        ui->Begin2D();
        window.Draw();
        window.TextBox(VIWnd::mUI->strings.GetString(949, VIWnd::mUI->language), 20, 0, window.Width() - 40, lines, (VIUICOLOR)0, 8);
        DrawPrompt(lines + 1, VIWnd::mUI->strings.GetString(896, VIWnd::mUI->language), VIWnd::mUI->strings.GetString(753, VIWnd::mUI->language));
        ui->End2D();
        break;
    }
    case 3:
        switch (key) {
        case 134:
            if (answer) {
                GotoScreen(20);
            } else {
                switch (VIMemCardStatus(0)) {
                case 0:
                    GotoScreen(62);
                    break;
                case 1:
                    GotoScreen(20);
                    break;
                case 2:
                case 3:
                case 4:
                case 5:
                    GotoScreen(30);
                    break;
                }
            }
            break;
        case 136:
            answer = 0;
            break;
        case 137:
            answer = 1;
            break;
        }
        break;
    }
    return 0;
}

int VIWndMcErr::ProcessScreen(int action, int key, int c)
{
    scePrintf("VIWndMcErr::ProcessScreen(mScreen = %d, Action = %d, Param1 = %d, Param2 = %d)\n", mScreen, action, key, c);
    switch (mScreen) {
    case 4:
        ProcessScreen04(action, key, c);
        break;
    case 10:
        ProcessScreen10(action, key, c);
        break;
    case 11:
        ProcessScreen11(action, key, c);
        break;
    case 12:
        ProcessScreen12(action, key, c);
        break;
    case 15:
        ProcessScreen15(action, key, c);
        break;
    case 16:
        ProcessScreen16(action, key, c);
        break;
    case 17:
        ProcessScreen17(action, key, c);
        break;
    case 20:
        ProcessScreen20(action, key, c);
        break;
    case 30:
        ProcessScreen30(action, key, c);
        break;
    case 50:
        ProcessScreen50(action, key, c);
        break;
    case 52:
        ProcessScreen52(action, key, c);
        break;
    case 54:
        ProcessScreen54(action, key, c);
        break;
    case 60:
        ProcessScreen60(action, key, c);
        break;
    case 61:
        ProcessScreen61(action, key, c);
        break;
    case 62:
        ProcessScreen62(action, key, c);
        break;
    case 63:
        ProcessScreen63(action, key, c);
        break;
    case 64:
        ProcessScreen64(action, key, c);
        break;
    }
    return 0;
}

void VIWndMcErr::DrawPrompt(int line, const unsigned short *left, const unsigned short *right)
{
    unsigned short text[256];
    scePrintf("VIWndMcErr::DrawPrompt()\n");
    int half = window.Width() >> 1;
    int third = window.Width() / 3;
    if (right) {
        if (answer == 0) {
            VIString::str8to16(text, sizeof(text), "|q");
            VIString::strcat16(text, sizeof(text), left);
            VIString::strcat16(text, sizeof(text), "|w");
        } else {
            VIString::strcpy16(text, sizeof(text), left);
        }
        window.TextBox(text, third - 200, line, 400, 1, (VIUICOLOR)(answer == 0), 8);
        if (answer == 1) {
            VIString::str8to16(text, sizeof(text), "|q");
            VIString::strcat16(text, sizeof(text), right);
            VIString::strcat16(text, sizeof(text), "|w");
        } else {
            VIString::strcpy16(text, sizeof(text), right);
        }
        window.TextBox(text, third * 2 - 200, line, 400, 1, (VIUICOLOR)(answer == 1), 8);
    } else {
        VIString::str8to16(text, sizeof(text), "|q");
        VIString::strcat16(text, sizeof(text), left);
        VIString::strcat16(text, sizeof(text), "|w");
        window.TextBox(text, half - 200, line, 400, 1, (VIUICOLOR)1, 8);
    }
}

int McErrSyncIdle(VIPad *pad)
{
    scePrintf("McErrSyncIdle ()\n");
    if (sWndMcErr.mScreen == 10)
        sWndMcErr.mScreen = 15;
    if (sWndMcErr.mScreen == 11)
        sWndMcErr.mScreen = 50;
    scePrintf("VIWndMcErr :: OnDrawSelf(mScreen = %d)\n", sWndMcErr.mScreen);
    sWndMcErr.ProcessScreen(0, 0, 0);
    if (pad) {
        VIConsolePad state;
        if (pad->Read(state)) {
            for (int i = 0; i < 20; i++) {
                if ((sWndMcErr.last.buttons[i] != 0.0f) != (state.buttons[i] != 0.0f)) {
                    if (state.buttons[i] != 0.0f) {
                        scePrintf("VIWndMcErr::OnKeyDown(KeyCode = %d)\n", i + 128);
                        sWndMcErr.ProcessScreen(3, i + 128, 0);
                    } else {
                        scePrintf("VIWndMcErr::OnKeyUp(KeyCode = %d)\n", i + 128);
                        sWndMcErr.ProcessScreen(4, i + 128, 0);
                    }
                }
            }
            sWndMcErr.last = state;
        }
    }
    return sWndMcErr.result;
}
