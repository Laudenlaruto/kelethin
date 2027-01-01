// VIGUISelectionGrid and VIGUIPage: the selected object.
#include "vistation.h"

extern "C" int strcmp(const char *a, const char *b);

void VIGUISelectionGrid::SelectObject(const char *name)
{
    if (name) {
        for (int i = 0; i < width; i++) {
            for (int j = 0; j < height; j++) {
                VIGUIObject *object = cells[i][j];
                if (object) {
                    const char *objectName = object->GetName();
                    if (objectName && strcmp(name, objectName) == 0) {
                        VIGUIObject *old = GetSelectedObject();
                        column = i;
                        row = j;
                        if (old != object && old)
                            old->SetSelected(false);
                        object->SetSelected(true);
                        return;
                    }
                }
            }
        }
    }
}

VIGUIObject *VIGUISelectionGrid::GetSelectedObject()
{
    VIGUIObject *object = 0;
    if (cells)
        object = cells[column][row];
    return object;
}

void VIGUIPage::SelectObject(const char *name)
{
    grid.SelectObject(name);
}

void VIGUIPage::OnKeyDown(int key)
{
    if (!renderer)
        return;
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    if (!station)
        return;
    VIUI *ui = &station->ui;
    int handled = 0;
    VIGUIObject *object = grid.GetSelectedObject();
    if (object)
        handled = object->OnKeyDown(key);
    if (handled)
        return;
    if (key == 135) {
        ui->SoundPlay((VIUISoundId)8);
        return renderer->GoBack();
    }
    int result = grid.HandleKeyPress(key);
    if (result == 0)
        ui->SoundPlay((VIUISoundId)11);
    else if (result == 1)
        ui->SoundPlay((VIUISoundId)9);
}
