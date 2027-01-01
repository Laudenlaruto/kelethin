// srs/VIWnd.
#include "viwnd.h"

void VIWnd::AddChild(VIWnd *child)
{
    children.Insert(child);
    child->parent = this;
}
