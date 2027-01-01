// VIWndReadMessage: Prev.
#include "viwndmessage.h"

void VIWndReadMessage::Prev()
{
    if (topRow > 0) {
        topRow--;
        mUI->SoundPlay((VIUISoundId)11);
    } else {
        mUI->SoundPlay((VIUISoundId)9);
    }
}
