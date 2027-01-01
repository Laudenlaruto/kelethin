// Destructors of engine classes that empty a list or set of owned objects.
#pragma implementation "viwnd.h"
#pragma implementation "viguiobject.h"
#include "viwnd.h"
#include "viguicombobox.h"
#include "vimaterial.h"
#include "viraster_class.h"

extern "C" void free(void *);
extern "C" void *memset(void *, int, __SIZE_TYPE__);

class VISurface;
class VIPrimBuffer;
class VIColorBuffer;
class VIMaterialPal;
class VIRFont;
VIRaster::~VIRaster()
{
    Close();
}

VIGUIComboBox::~VIGUIComboBox()
{
    for (ptrint it = options.Begin(); it != options.End();) {
        char *item = *(char **)it;
        ptrint next = options.Erase(it);
        if (item)
            free(item);
        it = next;
    }
    if (action) {
        free(action);
        action = 0;
    }
}

VIWnd::~VIWnd()
{
    for (int it = children.Begin(); it != children.End();) {
        int next = children.Next(it);
        VIWnd *child = children[it];
        it = next;
        RemoveChild(child);
        delete child;
    }
}

VIGUIObject::~VIGUIObject()
{
    memset(name, 0, sizeof(name));
    type = GUITYPE_OBJECT;
    renderer = 0;
    if (model) {
        delete model;
        model = 0;
    }
    x = 0;
    y = 0;
    width = 0;
    height = 0;
}
