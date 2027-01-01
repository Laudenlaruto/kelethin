// VIHSprite: the animations that play, its nodes and its middle.
#include "vihsprite.h"
#include "viscene.h"

class VIScene;

int VIHSprite::ErasePlay(int index, VIScene &scene)
{
    int count = plays[index].nodeCount;
    int node = plays[index].firstNode;
    while (count) {
        int next = playNodes.Next(node);
        if (playNodes.Erase(node) < 0)
            return -1;
        node = next;
        count--;
    }
    if (scene.ReleaseAnimation(plays[index].animation) < 0)
        return -1;
    return plays.Erase(index) < 0 ? -1 : 0;
}

int VIHSprite::FreezePlayback(int index, VIScene &scene)
{
    int count = plays[index].nodeCount;
    int node = plays[index].firstNode;
    for (; count > 0; count--) {
        playNodes[node].state = NODE_FREEZE;
        node = playNodes.Next(node);
    }
    if (ProcessPlayList(-1, scene) < 0)
        return -1;
    plays[index].type = VIPLAYBACK_STOPPED;
    plays[index].blend = 0;
    return 0;
}

int VIHSprite::AddInterpolatedPlayWithSync(int animation, int with, int time, VIScene &scene)
{
    int index = AddPlay(animation, (VIPlaybackType)plays[with].type, plays[with].speed, scene);
    if (index < 0)
        return -1;
    plays[index].blend = 1;
    plays[index].blendTime = time;
    return SyncTiming(index, with, scene) < 0 ? -1 : index;
}

int VIHSprite::SyncTiming(int index, int with, VIScene &scene)
{
    VIHSpritePlay &play = plays[index];
    VIHSpritePlay &other = plays[with];
    VIHSpriteAnim *animation = scene.Animation(play.animation);
    VIHSpriteAnim *otherAnimation = scene.Animation(plays[with].animation);
    if (animation->frameCount != otherAnimation->frameCount)
        return -1;
    play.elapsed = other.elapsed;
    play.frame = other.frame;
    play.part = other.part;
    play.nextFrame = other.nextFrame;
    play.time = other.time;
    play.duration = other.duration;
    return 0;
}

int VIHSprite::SetPlayFrame(int index, float frame, VIScene &scene)
{
    VIHSpriteAnim *animation = scene.Animation(plays[index].animation);
    VIHSpritePlay &play = plays[index];
    int whole = (int)frame;
    play.frame = whole;
    play.elapsed = (frame - whole) * play.step;
    if (play.type == VIPLAYBACK_ONCE) {
        if (play.frame > animation->frameCount - 1)
            play.frame = animation->frameCount - 1;
        play.nextFrame = play.frame + 1;
        if (play.nextFrame > animation->frameCount - 1) {
            play.nextFrame = play.frame;
            play.elapsed = 0.0f;
        }
    } else {
        play.frame = whole % animation->frameCount;
        play.nextFrame = play.frame + 1;
        if (play.nextFrame > animation->frameCount - 1)
            play.nextFrame = 0;
    }
    play.part = play.elapsed * play.duration;
    play.time = scene.GetTime();
    return 0;
}

// Not while it is on its way.
int VIHSprite::SetCenterTransform(VIVect3 &newCenter, const VIVect3 &rotation, float scale, const VIVect3 &position, VIScene &scene)
{
    if (!blendTime || scene.GetTime() - blendStart > blendTime) {
        centers[1] = newCenter;
        frames[1].rotation.ConvertFrom(rotation);
        frames[1].scale = scale;
        frames[1].position = position;
    }
    return 0;
}

int VIHSprite::StopCenterTransformBlend(VIScene &scene)
{
    VIHSpriteFrame frame;
    VIVect3 at;
    if (InterpTransAboutCenter(scene, at, frame) < 0)
        return -1;
    centers[1] = at;
    frames[1] = frame;
    blendTime = 0;
    return 0;
}

int VIHSprite::Add(int parent)
{
    VIVector<VIHSpriteNode> &playNodes = nodes;
    if (playNodes.size == 0)
        return -1;
    int index = playNodes.Add();
    if (index < 0)
        return -1;
    if (matrices.Add() < 0)
        return -1;
    playNodes[index].parent = parent;
    if (playNodes[parent].child == -1) {
        playNodes[parent].child = index;
    } else {
        int next = playNodes[parent].child;
        int last;
        do {
            last = next;
            next = playNodes[last].next;
        } while (next != -1);
        playNodes[last].next = index;
    }
    return index;
}
