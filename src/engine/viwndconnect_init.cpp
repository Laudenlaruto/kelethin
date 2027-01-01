// VIWndConnect::Init.
#include "viwndconnect.h"

int VIWndConnect::Init()
{
    selection = 0;
    connecting = 0;
    starting = 0;
    child = 0;
    countdown = 0;
    message.Init();
    message.SetVisible(false);
    AddChild(&message);
    restartRequired = 0;
    failing = 0;
    return 0;
}
