// srs/VIHSprite: the animations being played, and the root node.
#include "vihsprite.h"

class VIScene;

int VIHSprite::AddInterpolatedPlay(int animation, VIPlaybackType type, float speed, int time, VIScene &scene)
{
    int play = AddPlay(animation, type, speed, scene);
    if (play < 0)
        return -1;
    plays[play].blend = 1;
    plays[play].blendTime = time;
    return play;
}

int VIHSprite::EraseAllPlay(VIScene &scene)
{
    for (int play = plays.Begin(); play != plays.End();) {
        int next = plays.Next(play);
        ErasePlay(play, scene);
        play = next;
    }
    return 0;
}

int VIHSprite::StopPlayback(int play, VIScene &scene)
{
    if (ProcessPlayTiming(play, scene) < 0)
        return -1;
    plays[play].type = VIPLAYBACK_STOPPED;
    plays[play].blend = 0;
    return 0;
}

int VIHSprite::StopPlaybackAtCycle(int play, VIScene &scene)
{
    if (ProcessPlayTiming(play, scene) < 0)
        return -1;
    plays[play].type = VIPLAYBACK_ONCE;
    plays[play].blend = 0;
    return 0;
}

int VIHSprite::AddRoot()
{
    if (nodes.Size())
        return -1;
    int node = nodes.Add();
    if (node < 0)
        return -1;
    if (matrices.Add() < 0)
        return -1;
    return node;
}

int VIHSprite::SetBindPose()
{
    for (int i = 0; i < nodes.Size(); i++)
        nodes[i].place.Transform(nodes[i].bindPlace.rotation, nodes[i].bindPlace.scale, nodes[i].bindPlace.position);
    return 0;
}
