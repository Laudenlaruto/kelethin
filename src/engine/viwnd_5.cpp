// srs/VIWnd.
#include "viwnd.h"

class VIWnd;

void VIWnd::RemoveChild(VIWnd *child)
{
    children.Erase(children.Find(child));
    child->parent = 0;
}
