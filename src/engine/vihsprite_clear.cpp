// VIHSprite: letting go of everything, and its playbacks.
#include "vihsprite.h"
#include "viscene.h"

int VIHSprite::Clear()
{
    if (nodes.Clear() < 0)
        return -1;
    if (matrices.Clear() < 0)
        return -1;
    if (triggers.Clear() < 0)
        return -1;
    if (attachments.Clear() < 0)
        return -1;
    if (plays.Clear() < 0)
        return -1;
    if (playNodes.Clear() < 0)
        return -1;
    scale = 1.0f;
    refMap = -1;
    animation = -1;
    return 0;
}

int VIHSprite::StopAllPlayback(VIScene &scene)
{
    for (int i = plays.Begin(); i != plays.End();) {
        int next = plays.Next(i);
        if (ProcessPlayTiming(i, scene) >= 0) {
            plays[i].type = VIPLAYBACK_STOPPED;
            plays[i].blend = 0;
        }
        i = next;
    }
    return 0;
}

int VIHSprite::Process(int camera, VIScene &scene)
{
    if (scene.GetTime() != processTime) {
        if (plays.Size() > 0) {
            if (ProcessPlayList(camera, scene) < 0)
                return -1;
            if (ProcessHierarchy() < 0)
                return -1;
        } else {
            if (SetBindPose() < 0)
                return -1;
        }
    }
    processTime = scene.GetTime();
    return 0;
}
