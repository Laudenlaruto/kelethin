// srs/VIUI: playing one of the interface sounds.
#include "viui.h"
#include "vistring.h"

int VIUI::SoundPlay(VIUISoundId id)
{
    char name[64];
    VIString::str16to8(name, 0x40, sounds.GetString(id, 0));
    VIUISound *sound = GetUISound(id);
    if (!sound)
        return -1;
    return SoundPlay(name, sound->volume);
}
