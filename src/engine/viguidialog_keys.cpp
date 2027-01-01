// VIGUIDialog: its keys.
#include "vistation.h"

extern "C" int strcmp(const char *a, const char *b);

void VIGUIDialog::OnKeyDown(int key)
{
    if (!renderer)
        return;
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    if (!station)
        return;
    VIUI &ui = station->ui;
    if (question) {
        if (key == 135) {
            question = 0;
            ui.SoundPlay(VIUISOUND_BACK);
            window.Close(false);
        } else if (key == 134) {
            if (strcmp(action, "DisconnectConfirmed") == 0)
                renderer->ActionOccured(action);
        }
        return;
    }
    if (key == 134 || strcmp(action, "DisconnectConfirmed") == 0) {
        if (action[0]) {
            renderer->ActionOccured(action);
            return;
        }
    }
    if (key == 134 || key == 135) {
        ui.SoundPlay(VIUISOUND_BACK);
        window.Close(false);
    }
    if (key == 138) {
        if (scroll > 0) {
            scroll--;
            ui.SoundPlay(VIUISOUND_KEY);
        } else {
            ui.SoundPlay(VIUISOUND_NO);
        }
    }
    if (key == 139) {
        if (scroll < lines - 7) {
            scroll++;
            ui.SoundPlay(VIUISOUND_KEY);
        } else {
            ui.SoundPlay(VIUISOUND_NO);
        }
    }
}
