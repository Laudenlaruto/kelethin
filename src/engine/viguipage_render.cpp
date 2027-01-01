// VIGUIPage: drawing its objects, and the destructor.
#pragma implementation "viguipage.h"
#define VILIST_EXTERN
#define VIGUIPAGE_INLINE
#include "vistation.h"

extern "C" int printf(const char *format, ...);

void VIGUIPage::Render()
{
    if (!renderer)
        return;
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    if (!station)
        return;
    VIUI &ui = station->ui;
    ui.Begin2D();
    VIGUIObject *selected = grid.GetSelectedObject();
    for (ptrint i = objects.Begin(); i != objects.End(); i = objects.Next(i)) {
        VIGUIObject *object = objects[i];
        if (object) {
            if (object == selected || object->GetButtonX() < 0)
                object->Render(1.0f);
            else
                object->Render(1.0f);
        }
    }
    if (selector && selected) {
        short x = selected->GetX();
        short y = selected->GetY();
        if (selectorX != -1)
            x = selectorX;
        if (selectorY != -1)
            y = selectorY;
        selector->SetPosition(x, y);
        selector->Render(alpha);
    }
    ui.End2D();
    alpha += alphaStep;
    if (selector)
        selector->SetAlphaTarget(alpha);
    if (alpha > 1.0f) {
        alpha = 1.0f;
        alphaStep = -alphaStep;
    } else if (alpha < 0.3f) {
        alpha = 0.3f;
        alphaStep = -alphaStep;
    }
}

VIGUIPage::~VIGUIPage()
{
    printf("Page destructor for %s\n", name);
    for (ptrint i = objects.Begin(); i != objects.End();) {
        VIGUIObject *object = objects[i];
        ptrint next = objects.Erase(i);
        if (object)
            delete object;
        i = next;
    }
    if (selector) {
        delete selector;
        selector = 0;
    }
    InternalInit();
}
