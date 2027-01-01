// srs/VIScene: adding an empty animation.
#include "vihsprite.h"
#include "viscene.h"

int VIScene::CreateAnimation(int reference)
{
    VIHSpriteAnim *a = new (operator new(sizeof(VIHSpriteAnim))) VIHSpriteAnim;
    int index = animations.Add(a);
    if (index < 0)
        return -1;
    if (reference)
        a->users++;
    return index;
}
