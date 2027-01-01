// VIHSprite::AddPlay: starts an animation.
#define VIREFMAP_NODE
#include "vihsprite.h"
#include "viscene.h"

enum { BLEND_NONE, BLEND_IN };

int VIHSprite::AddPlay(int index, VIPlaybackType type, float factor, VIScene &scene)
{
    VIRefMap *names = scene.RefMap(refMap);
    VIHSpriteAnim *animation = scene.Animation(index);
    int play = plays.Add();
    if (play < 0)
        return -1;
    if (scene.ShareAnimation(index) < 0)
        return -1;
    plays[play].interpolates = 1;
    plays[play].animation = index;
    plays[play].type = type;
    plays[play].blend = BLEND_NONE;
    plays[play].blendStart = scene.GetTime();
    plays[play].blendTime = 0;
    plays[play].blendPart = 0.0f;
    plays[play].rate = animation->playRate;
    plays[play].speed = factor;
    plays[play].frame = 0;
    plays[play].nextFrame = 0;
    plays[play].elapsed = 0.0f;
    plays[play].part = 0.0f;
    plays[play].time = scene.GetTime();
    plays[play].duration = 0.0f;
    plays[play].nodeCount = 0;
    plays[play].firstNode = -1;
    plays[play].lastNode = -1;
    for (int i = 0; i < animation->nodeCount; i++) {
        int node = names->Node(animation->nodes[i].refID);
        if (node != -1) {
            int playNode = playNodes.Add();
            if (playNode < 0)
                return -1;
            if (plays[play].nodeCount == 0)
                plays[play].firstNode = playNode;
            plays[play].lastNode = playNode;
            playNodes[playNode].node = node;
            playNodes[playNode].state = NODE_PLAYS;
            playNodes[playNode].firstFrame = animation->nodes[i].firstFrame;
            plays[play].nodeCount++;
        }
    }
    return PrecalcPlayback(play) < 0 ? -1 : play;
}
