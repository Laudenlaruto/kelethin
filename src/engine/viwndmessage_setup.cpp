// VIWndMessage::Setup, narrow-title overload.
#include "viwndmessage.h"

class VIVect2I;

void VIWndMessage::Setup(const char *title, const unsigned short *text, VIMESSAGEPROMPT prompt, const VIVect2I &size,
                        int flags)
{
    unsigned short buffer[0x100];
    VIString::str8to16(buffer, 0x200, title);
    Setup(buffer, text, prompt, size, flags);
}
