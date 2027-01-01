// VICSprite: the place of a slot in the world.
#define VIMATRIX44_CTOR
#include "vicsprite.h"
#include "viscene.h"

int VICSprite::CalcSlotWorldTransform(VICSpriteNodeID slot, ptrint actor, VIScene &scene, VIMatrix44 &result)
{
    VIMatrix44 world;
    if (nodeIDs[slot] != -1) {
        scene.GetActorTransform(actor, world);
        CalcNodeTransform(nodeIDs[slot], world, scene, result);
    } else {
        scene.GetActorTransform(actor, result);
    }
    return 0;
}
