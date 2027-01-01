// VIGUIPageBuilder: makes a page from its XML file.
#ifndef VIGUIPAGEBUILDER_H
#define VIGUIPAGEBUILDER_H

#include "viguipage.h"

class VIGUIPageBuilder {
public:
    VIGUIPageBuilder(VIWndGenericRenderer *renderer);
    VIGUIPage *BuildPageFromFile(const char *name);
    VIGUIPage *BuildPageFromBuffer(const char *buffer, int length);
    void SetCurrentGUIPage(VIGUIPage *newPage);
    VIGUIPage *GetCurrentGUIPage();
    void SetCurrentGUIObject(VIGUIObject *newObject);
    VIGUIObject *GetCurrentGUIObject();
    VIWndGenericRenderer *GetGenericRenderer();

    VIGUIPage *page;            // 0x0
    VIGUIObject *object;        // 0x4
    VIWndGenericRenderer *renderer; // 0x8
};

#endif
