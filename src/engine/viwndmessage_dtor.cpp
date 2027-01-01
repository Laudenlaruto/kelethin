// VIWndMessage, VIWndReadMessage and VIWndStationLogin destructors.
#pragma implementation "viwndmessage.h"
#pragma implementation "viwndstationlogin.h"
#include "viwndmessage.h"
#include "viwndstationlogin.h"

VIWndMessage::~VIWndMessage()
{
}

VIWndReadMessage::~VIWndReadMessage()
{
    Clear();
}

VIWndStationLogin::~VIWndStationLogin()
{
}
