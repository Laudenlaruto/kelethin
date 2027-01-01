// VIStation EULA reception.
#include "vistation.h"

void VIStation::ReceiveEula(int error, const unsigned short *text, int length)
{
    if (error == 0)
        return eula.SetText(text, length);
}
