// VIWndGenericRenderer: the pages of the online part: starting, its messages and drawing.
#pragma implementation "viwndgenericrenderer.h"
#include "vistation.h"
#include "vinetworkstatus.h"
#include "viguipagebuilder.h"
#include "vifile.h"

extern "C" {
int printf(const char *format, ...);
void *memset(void *to, int value, __SIZE_TYPE__ size);
void *__wrap_malloc(unsigned int size);
void *__wrap_memalign(unsigned int alignment, unsigned int size);
void __wrap_free(void *p);
int VIHashResourceID(const char *name);
}

const char *LoadSRSServer();
extern int mcerror;
extern int mcerring;

VIWndGenericRenderer::VIWndGenericRenderer() : realm(this, LoadSRSServer())
{
    child = 0;
    page = 0;
    unknown54C = -1;
    unknown3C = 0;
    dialog = 0;
    unknown550 = 0;
    returnCode = 0;
    ready = 0;
    errors = 0;
    unknown544 = 0;
    unknown548 = 0;
    removed = 0;
    creating = 0;
    onlyPage = 0;
    memset(unknown4C4, 0, sizeof(unknown4C4));
    memset(unknown504, 0, sizeof(unknown504));
    memset(user, 0, sizeof(user));
    memset(password, 0, sizeof(password));
    memset(unknown40, 0, sizeof(unknown40));
}

VIWndGenericRenderer::~VIWndGenericRenderer()
{
    if (child) {
        RemoveChild(child);
        delete child;
        child = 0;
    }
    for (ptrint i = pages.Begin(); i != pages.End();) {
        delete pages[i];
        ptrint next = pages.Next(i);
        pages.Erase(i);
        i = next;
    }
    page = 0;
    if (dialog) {
        delete dialog;
        dialog = 0;
    }
}

void VIWndGenericRenderer::PostInit()
{
    VIStation *app = (VIStation *)GetAppPtr();
    editOwner = 0;
    tickStart = VITimer::GetTime();
    if (!mcerror) {
        char *buffer = (char *)__wrap_malloc(0x32000);
        memset(buffer, 0, 0x32000);
        {
            VIFile file;
            printf("!!Not Using mem card\n");
            __wrap_free(buffer);
            if (file.Open("/station.pak", 33) == 0) {
                file.Seek(0, VIFile::SEEK_FROM_END);
                int size = file.Tell();
                if (size <= 0)
                    return;
                buffer = (char *)__wrap_memalign(64, size + 1);
                memset(buffer, 0, size + 1);
                file.Seek(0, VIFile::SEEK_BEGIN);
                file.Read(buffer, size);
                file.Close();
                files.ParseFileStructureData(buffer, size);
                __wrap_free(buffer);
            }
        }
        if (app->mode == 1)
            AddPage("data/ui/SRSMains.xml");
        else
            AddPage("data/ui/SRSMainc.xml");
    }
    dialog = new VIGUIDialog;
    dialog->Init(this, 0, 0);
    if (mcerror) {
        dialog->Show(UI()->GetString(767), "DisconnectConfirmed");
        dialog->SetText(UI()->GetString(1341), false);
        ready = 1;
    } else {
        if (!child)
            child = new VIWndEdit;
        child->SetVisible(false);
        child->leftTop = VIVect2I(32, 190);
        child->SetAppPtr(GetAppPtr());
        child->ClearText();
        AddChild(child);
        ready = 1;
    }
}

void VIWndGenericRenderer::AddPage(VIGUIPage *added)
{
    if (added) {
        pages.Insert(added, pages.Begin());
        page = added;
    }
}

void VIWndGenericRenderer::AddPage(const char *name)
{
    if (name) {
        VIGUIPageBuilder builder(this);
        VIGUIPage *added = builder.BuildPageFromFile(name);
        if (added)
            AddPage(added);
    }
}

// The month's English name for the one in the player's language.
const char *VIWndGenericRenderer::GetValidMonth(const char *month)
{
    VIStation *app = (VIStation *)GetAppPtr();
    if (app) {
        VIUI &ui = app->ui;
        unsigned short text[1024];
        VIString::snprintf16(text, sizeof(text), "%s", month);
        if (VIString::strcmp16(text, ui.GetString(1408)) == 0)
            return "Jan";
        if (VIString::strcmp16(text, ui.GetString(1409)) == 0)
            return "Feb";
        if (VIString::strcmp16(text, ui.GetString(1410)) == 0)
            return "Mar";
        if (VIString::strcmp16(text, ui.GetString(1411)) == 0)
            return "Apr";
        if (VIString::strcmp16(text, ui.GetString(1412)) == 0)
            return "May";
        if (VIString::strcmp16(text, ui.GetString(1413)) == 0)
            return "Jun";
        if (VIString::strcmp16(text, ui.GetString(1414)) == 0)
            return "Jul";
        if (VIString::strcmp16(text, ui.GetString(1415)) == 0)
            return "Aug";
        if (VIString::strcmp16(text, ui.GetString(1416)) == 0)
            return "Sep";
        if (VIString::strcmp16(text, ui.GetString(1417)) == 0)
            return "Oct";
        if (VIString::strcmp16(text, ui.GetString(1418)) == 0)
            return "Nov";
        if (VIString::strcmp16(text, ui.GetString(1419)) == 0)
            return "Dec";
    }
    return "Jan";
}

extern const char D_011D45C8[]; // "DisconnectConfirmed"

void VIWndGenericRenderer::OnDrawSelf()
{
    VIStation *app = (VIStation *)GetAppPtr();
    if (removed) {
        printf("!!!Removing the child\n");
        RemoveChild(removed);
        removed = 0;
        return;
    }
    if (onlyPage) {
        page->Render();
        if (dialog && dialog->IsOpen())
            dialog->Render();
        return;
    }
    if (!IsReady())
        PostInit();
    if (!IsReady())
        return;
    if (mcerror == 1) {
        if (dialog && dialog->IsOpen())
            dialog->Render();
        return;
    }
    if (page) {
        static int renderCount;
        if (renderCount < 1000)
            renderCount++;
        page->Render();
        if (!app->pad.state) {
            app->StopEula();
            child->SetVisible(false);
            app->current = this;
            app->windows.SetFocus(this, true);
            dialog->SetText(UI()->GetString(1862), false);
            dialog->Show(UI()->GetString(1863), 0);
        }
        if (dialog && dialog->IsOpen())
            dialog->Render();
        VINetworkStatus status;
        status.Initialize();
        if (status.CheckNetwork()) {
            app->StopEula();
            child->SetVisible(false);
            app->current = this;
            app->windows.SetFocus(this, true);
            printf("Network disconnected\n");
            dialog->SetText(UI()->GetString(1395), false);
            dialog->Show(UI()->GetString(1306), D_011D45C8);
        } else {
            realm.process();
        }
    }
}

void VIWndGenericRenderer::OnMessage(VIWnd *from, int message, ptrint value, ptrint extra)
{
    printf("!!Entered OnMessage, id == %i\n", message);
    switch (message) {
    case 307:
        SetFocus(this, true);
        break;
    case 0x1104:
        SetFocus(from, true);
        break;
    case 0x1100:
        AddChild(from);
        break;
    case 0x1102:
        printf("!!!Remove Child.....\n");
        removed = from;
        printf("!!!removing child, param = %i\n", value);
        break;
    case 0x1106:
        if (value == 3)
            mcerror = 1;
        printf("DONE!  code = %i\n", value);
        mcerring = 0;
        SetFocus(this, true);
        errors++;
        break;
    case 308:
        break;
    default:
        printf("!!Yo, its the default!\n");
        VIWnd::OnMessage(from, message, value, extra);
        break;
    }
    if (page) {
        if (dialog && dialog->IsOpen())
            dialog->OnMessage(from, message, value, extra);
        else
            page->OnMessage(from, message, value, extra);
    }
}

void VIWndGenericRenderer::DrawBackdrop(VIUI *ui, int second, const unsigned short *title, const unsigned short *text)
{
    ui->Blit(VIHashResourceID(second ? "P:\\studio\\eqps2\\Game_Assets\\UI\\2stbk00.tga" : "P:\\studio\\eqps2\\Game_Assets\\UI\\stbk00.tga"), VIVect2I(0, 0), VIALPHABLEND_NONE, 1.0f, 0);
    ui->Blit(VIHashResourceID(second ? "P:\\studio\\eqps2\\Game_Assets\\UI\\2stbk10.tga" : "P:\\studio\\eqps2\\Game_Assets\\UI\\stbk10.tga"), VIVect2I(320, 0), VIALPHABLEND_NONE, 1.0f, 0);
    VIUIWindow window;
    window.Init(ui, VIVect2I(0, 0), VIVect2I(520, 210), 200, 14, 0);
    window.Close(true);
    if (title && text) {
        ui->StretchBlitEx((VIUITexId)61, window.Corner() + VIVect2I(0, 12), window.End() - window.Corner() + VIVect2I(0, 9), VIALPHABLEND_3, 0.5f);
        window.TextBox(title, 10, 0, 180, 1, VIColor32F(1.0f, 1.0f, 1.0f, 1.0f), 8);
        window.TextBox(text, 10, 2, 180, 14, VIColor32F(1.0f, 1.0f, 1.0f, 1.0f), 0);
    }
}
