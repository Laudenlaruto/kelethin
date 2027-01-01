// VIHSprite: a second one with the same nodes and animations, and the end of one.
#include "vihsprite.h"
#include "viscene.h"
#include "vicsprite.h"

int VIHSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VIHSprite *copy = (VIHSprite *)scene.Sprite(index);
    if (copy->nodes.Init(nodes) < 0)
        return -1;
    if (copy->matrices.Init(matrices) < 0)
        return -1;
    if (copy->triggers.Init(triggers) < 0)
        return -1;
    if (copy->attachments.Init(attachments) < 0)
        return -1;
    if (copy->plays.Init(plays) < 0)
        return -1;
    if (copy->playNodes.Init(playNodes) < 0)
        return -1;
    copy->CopyBounds(*this);
    copy->lod = lod;
    copy->scale = scale;
    copy->centers[0] = centers[0];
    copy->centers[1] = centers[1];
    copy->frames[0] = frames[0];
    copy->frames[1] = frames[1];
    copy->refMap = refMap;
    copy->animation = animation;
    int i;
    for (i = attachments.Begin(); i != attachments.End(); i = attachments.Next(i)) {
        if (scene.ShareSprite(attachments[i].sprite) < 0)
            return -1;
    }
    for (i = plays.Begin(); i != plays.End(); i = plays.Next(i)) {
        if (scene.ShareAnimation(plays[i].animation) < 0)
            return -1;
    }
    if (scene.ShareAnimation(animation) < 0)
        return -1;
    return scene.ShareRefMap(refMap) < 0 ? -1 : index;
}

int VIHSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide)
{
    if (id && dictionary.Remove(*this) < 0)
        return -1;
    int i;
    for (i = attachments.Begin(); i != attachments.End(); i = attachments.Next(i)) {
        if (scene.ReleaseSprite(attachments[i].sprite) < 0)
            return -1;
    }
    for (i = plays.Begin(); i != plays.End(); i = plays.Next(i)) {
        if (scene.ReleaseAnimation(plays[i].animation) < 0)
            return -1;
    }
    if (animation != -1 && scene.ReleaseAnimation(animation) < 0)
        return -1;
    return scene.ReleaseRefMap(refMap) < 0 ? -1 : 0;
}
