// VIWndPatcher: its long message.
#pragma implementation "viwndpatcher.h"
#include "viwndpatcher.h"
#include "vicontainers.h"

template VIArray<VIVect3>::VIArray();

template VIArray<VIVect3>::~VIArray();

void VIWndPatcher::AppendMessage(const unsigned short *text)
{
    readMessage.AppendMessage(text);
}
