// Small accessors of srs/VIWndOptions.
#include "viwndoptions.h"

void VIWndOptions::OnKeyUp(int a0)
{
}

int VIWndOptions::Back()
{
    if (page >= 0) {
        page = -1;
        mUI->SoundPlay(VIUISOUND_BACK);
        return 0;
    }
    mUI->SoundPlay(VIUISOUND_BACK);
    return 1;
}
