// VIHSprite::ProcessPlayList: puts the frames of all animations that play into the nodes.
#include "vihsprite.h"
#include "viscene.h"

enum { BLEND_NONE, BLEND_IN };

int VIHSprite::ProcessPlayList(int level, VIScene &scene)
{
    VIHSpriteFrame from;
    VIHSpriteFrame to;
    VIHSpriteFrame out;
    int frame;
    int nextFrame;
    VIHSpriteAnim *animation;
    float part;
    float blendPart;
    int count;
    int index;

    if (scene.GetTime() == time)
        return 0;
    time = scene.GetTime();
    for (int i = plays.Begin(); i != plays.End(); i = plays.Next(i)) {
        animation = scene.Animation(plays[i].animation);
        if (ProcessPlayTiming(i, scene) < 0)
            return -1;
        count = plays[i].nodeCount;
        index = plays[i].firstNode;
        frame = plays[i].frame;
        nextFrame = plays[i].nextFrame;
        part = plays[i].part;
        blendPart = plays[i].blendPart;
        for (; count > 0; count--) {
            int first = playNodes[index].firstFrame;
            VIHSpriteNode &node = nodes[playNodes[index].node];
            if (level < node.level) {
                if (playNodes[index].state != NODE_FROZEN) {
                    if (!animation->format) {
                        VIHSpriteFrame *a = &((VIHSpriteFrame *)animation->frames)[first + frame];
                        VIHSpriteFrame *b = &((VIHSpriteFrame *)animation->frames)[first + nextFrame];
                        from = *a;
                        to = *b;
                    } else {
                        VIHSpritePackFrame *a = &((VIHSpritePackFrame *)animation->frames)[first + frame];
                        VIHSpritePackFrame *b = &((VIHSpritePackFrame *)animation->frames)[first + nextFrame];
                        from.Unpack(*a);
                        to.Unpack(*b);
                    }
                    if (playNodes[index].state == NODE_FREEZE) {
                        playNodes[index].state = NODE_FROZEN;
                        playNodes[index].frozen = from;
                    }
                } else {
                    from = playNodes[index].frozen;
                    to = playNodes[index].frozen;
                }
                if (!plays[i].interpolates)
                    out = from;
                else
                    out.Interpolate(from, to, part);
                switch (plays[i].blend) {
                case BLEND_NONE:
                    node.frame = out;
                    break;
                case BLEND_IN:
                    out.rotation.Slerp(node.frame.rotation, out.rotation, blendPart);
                    out.scale = VIHSpriteFrame::Lerp(node.frame.scale, out.scale, blendPart);
                    out.Move(node.frame.position, out.position, blendPart);
                    node.frame = out;
                    break;
                }
            } else {
                node.frame = node.bind;
            }
            index = playNodes.Next(index);
        }
    }
    return 0;
}
