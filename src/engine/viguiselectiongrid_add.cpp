// srs/VIGUISelectionGrid: the objects of a page by column and row.
#include "viguipage.h"

extern "C" void *memset(void *to, int value, __SIZE_TYPE__ size);

void VIGUISelectionGrid::Init(int newWidth, int newHeight)
{
    width = newWidth;
    height = newHeight;
    cells = new VIGUIObject **[newWidth];
    for (int i = 0; i < width; i++) {
        cells[i] = new VIGUIObject *[height];
        memset(cells[i], 0, height * sizeof(VIGUIObject *));
    }
}

void VIGUISelectionGrid::AddObject(VIGUIObject *object, int x, int y)
{
    if (x >= 0 && x < width && y >= 0 && y < height && cells) {
        cells[x][y] = object;
        if (x == column && y == row)
            object->SetSelected(true);
    }
}
