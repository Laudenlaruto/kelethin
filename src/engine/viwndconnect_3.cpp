// srs/VIWndConnect.
#include "viwndconnect.h"

extern "C" int ezNetCtlDownInterface(int id);

void VIWndConnect::EndConnect()
{
    ezNetCtlDownInterface(0);
    connecting = 0;
    starting = 0;
}
