// Small accessors of srs/VIWndReadMessage.
#include "viwndmessage.h"

const unsigned short *VIWndReadMessage::Message() const
{
    return text;
}

int VIWndReadMessage::Init()
{
    Clear();
    return 0;
}

void VIWndReadMessage::Clear()
{
    text[0] = 0;
}

void VIWndReadMessage::AppendMessage(const unsigned short *text)
{
    VIString::strcat16(this->text, 0x4000, text);
}
