// VIWndSplash: Init.
#include "viwndsplash.h"

class VIScene;

int VIWndSplash::Init(VIScene *newScene)
{
    scene = newScene;
    item = 0;
    startOffline = 0;
    connect.Init();
    connect.SetVisible(false);
    AddChild(&connect);
    message.Init();
    message.SetVisible(false);
    AddChild(&message);
    options.Init(newScene);
    options.SetVisible(false);
    AddChild(&options);
    child = 0;
    retries = 0;
    drawn = 0;
    noController = 0;
    newController = 0;
    play = 0;
    return 0;
}
