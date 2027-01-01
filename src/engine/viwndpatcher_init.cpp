// VIWndPatcher::Init.
#include "viwndpatcher.h"

int VIWndPatcher::Init()
{
    selection = 0;
    message.Init();
    message.SetVisible(false);
    AddChild(&message);
    readMessage.Init();
    readMessage.SetVisible(false);
    AddChild(&readMessage);
    state = 0;
    return 0;
}
