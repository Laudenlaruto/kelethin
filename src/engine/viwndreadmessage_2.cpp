// srs/VIWndReadMessage.
#include "viwndmessage.h"

void VIWndReadMessage::SetMessage(const unsigned short *newText)
{
    VIString::strcpy16(text, 0x4000, newText);
    changed = 1;
}
