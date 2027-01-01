// VIWndEdit action sounds.
#include "viwndedit.h"

void VIWndEdit::PlayActionSound(bool ok)
{
    mUI->SoundPlay(ok ? VIUISOUND_KEY : VIUISOUND_NO);
}
