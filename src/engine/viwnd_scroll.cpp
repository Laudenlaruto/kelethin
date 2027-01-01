// Scrolling down in the licence and message windows.
#include "viwndeula.h"

void VIWndEula::Down()
{
    if (topRow < lineCount - 0x11) {
        topRow++;
        mUI->SoundPlay(VIUISOUND_KEY);
    } else {
        mUI->SoundPlay(VIUISOUND_NO);
    }
}

void VIWndReadMessage::Next()
{
    if (topRow < rows - 7) {
        topRow++;
        mUI->SoundPlay(VIUISOUND_KEY);
    } else {
        mUI->SoundPlay(VIUISOUND_NO);
    }
}
