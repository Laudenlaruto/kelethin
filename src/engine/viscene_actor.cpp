// srs/VIScene: the first actor of the actor list.
#include "viscene.h"

class VIActor;

ptrint VIScene::GetFirstActor() const
{
    ptrint i = actors.Begin();
    if (i != actors.End())
        return actors.Begin();
    return -1;
}
