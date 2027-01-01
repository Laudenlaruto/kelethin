// VIWndGenericRenderer: the window of the online part, which shows its pages, with the message box, the text field and the connection.
// Pages and their objects only need viguipage.h.
#ifndef VIWNDGENERICRENDERER_H
#define VIWNDGENERICRENDERER_H

#pragma interface

#include "viwndedit.h"
#include "viguidialog.h"
#include "viflatfile.h"

class VIWndGenericRenderer;

// The online service is compiled with the headers of the C++ library (config/cflags.txt: src/engine/service). A file that has included
// service/virealminterface.h, and every file on the PC, gets the class itself; the others only its size and what they call of it.
#ifdef FAYDARK_PC
#include "service/virealminterface.h"
#endif
#ifndef VIREALMINTERFACE_H
class VIRealmInterface {
public:
    VIRealmInterface(VIWndGenericRenderer *renderer, const char *server);
    ~VIRealmInterface();
    void process();

    long unknown0[0x9490 / 8];
};
#endif

class VIWndGenericRenderer : public VIWnd {
public:
    VIWndGenericRenderer();
    virtual ~VIWndGenericRenderer();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init();
    void PostInit();
    int InitDone();
    void Finish();
    void AddPage(const char *file);
    void AddPage(VIGUIPage *newPage);
    void GoBack();
    void PopDialog();
    void ForceDisconnect();
    void ActionOccured(const char *action);
    void ParseHostsFile(VIFlatFile *file);
    void ParseHostsBuffer(const char *text);
    void ParseConfigFile(VIFlatFile *file);
    void ParseConfigBuffer(const char *text);
    void SetStationName(const char *name);
    void SetPassword(const char *text);
    const char *GetValidMonth(const char *month);
    bool ValidateString(VIGUIPage *page, const char *text, const char *const label, VIColor32F color);
    int BeginEdit(VIWnd *owner, const unsigned short *title, const unsigned short *text, int length, int secret);
    const unsigned short *EndEdit();
    int IsInEdit();
    VIWndEdit *WndEdit();
    void DrawBackdrop(VIUI *ui, int second, const unsigned short *title, const unsigned short *text);
    void DrawTick(VIUI *ui, VIVect2I at);
    void ResetTick();

    VIWndEdit *GetWndEdit() { return child; }
    VIGUIPage *GetCurrentPage() { return page; }
    VIGUIDialog *GetDialog() { return dialog; }
    char *GetStationName() { return user; }
    char *GetPassword() { return password; }
    int GetReturnCode() { return returnCode; }
    void SetReturnCode(int code) { returnCode = code; }
    int IsReady() const { return ready; }       // ours

    VIWndEdit *child;           // 0x0024: the text field of a page, while it is open
    VIList<VIGUIPage *> pages;  // 0x0028: the last one first
    VIGUIPage *page;            // 0x0034
    VIGUIDialog *dialog;        // 0x0038
    int unknown3C;
    char unknown40[1024];
    int onlyPage;               // 0x0440
    char user[64];              // 0x0444
    char password[64];          // 0x0484
    char unknown4C4[64];
    char unknown504[64];
    int unknown544;
    int unknown548;
    int unknown54C;
    int unknown550;
    VIFlatFileStructure files;  // 0x0554
    int returnCode;             // 0x0578: not 0 when the part is over
    int ready;                  // 0x057C
    int errors;                 // 0x0580
    VIWnd *removed;             // 0x0584
    int creating;               // 0x0588
    VIWnd *editOwner;           // 0x058C: not 0 while the text field below is open
    VIWndEdit edit;             // 0x0590
    long tickStart;             // 0x0750
    VIRealmInterface realm;     // 0x0758
};

#endif
