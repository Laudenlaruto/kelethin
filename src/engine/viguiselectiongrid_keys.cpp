// VIGUISelectionGrid: moving the selection with the keys, and the destructor.
#pragma implementation "viguiobject.h"
#pragma implementation "viguipage.h"
#include "viguipage.h"

int VIGUISelectionGrid::HandleKeyPress(int key)
{
    int result = 2;
    if (!cells)
        return result;
    VIGUIObject *old = cells[column][row];
    if (key == 139) {
        result = 1;
        if (row + 1 < height) {
            if (cells[column][row + 1]) {
                row++;
            } else {
                int next = row + 1;
                for (int i = column - 1; i >= 0; i--) {
                    if (cells[i][next]) {
                        row = next;
                        column = i;
                    }
                }
            }
        }
    } else if (key == 138) {
        result = 1;
        if (row - 1 >= 0 && cells[column][row - 1])
            row--;
    } else if (key == 136) {
        result = 1;
        if (column - 1 >= 0 && cells[column - 1][row]) {
            column--;
            if (cells[column][row] == cells[column + 1][row])
                HandleKeyPress(136);
        }
    } else if (key == 137) {
        result = 1;
        if (column + 1 < width && cells[column + 1][row])
            column++;
    }
    VIGUIObject *object = 0;
    if (cells)
        object = cells[column][row];
    if (old != object) {
        result = 0;
        if (old)
            old->SetSelected(false);
        if (object)
            object->SetSelected(true);
    }
    return result;
}

VIGUISelectionGrid::~VIGUISelectionGrid()
{
    if (cells) {
        for (int i = 0; i < width; i++) {
            if (cells[i])
                delete[] cells[i];
            cells[i] = 0;
        }
        if (cells)
            delete[] cells;
    }
    width = -1;
    height = -1;
    column = 0;
    row = 0;
    cells = 0;
}
