// srs/VIGUISelectionGrid: the selected object.
#include "viguipage.h"

VIGUIObject *VIGUISelectionGrid::GetSelectedObject()
{
    VIGUIObject *object = 0;
    if (cells)
        object = cells[column][row];
    return object;
}
