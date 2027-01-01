// VILODSprite collision and query forwarders to the current sprite.
#include "viscene.h"

int VILODSprite::Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &result)
{
    return scene.Sprite(levels[0].sprite)->Collide(sphere, filter, scene, result);
}

int VILODSprite::Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &result)
{
    return scene.Sprite(levels[0].sprite)->Collide(ray, filter, scene, result);
}

int VILODSprite::QueryIntersection(const VIBBox &box, VIQueryTriList &list, const VIMatrix44 &matrix, VIScene &scene)
{
    return scene.Sprite(levels[0].sprite)->QueryIntersection(box, list, matrix, scene);
}
