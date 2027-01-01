// VIGUIPage: a new object, in the order of depth and in the grid of what can be selected.
#define VIGUIPAGE_INLINE
#include "viguipage.h"

void VIGUIPage::AddGUIObject(VIGUIObject *object, int column, int row)
{
    AddGUIObject(object);
    grid.AddObject(object, column, row);
}
