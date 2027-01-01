// Small accessors of srs/VIHSprite_2.

#include "vihsprite.h"
#include "vielements.h"

int VIHSprite::GetDefaultAnim()
{
    return animation;
}

float VIHSprite::GetDefaultScale() const
{
    return scale;
}

int VIHSprite::Init()
{
    return Clear() < 0 ? -1 : 0;
}

int VIHSprite::Root()
{
    return nodes.size ? 0 : End();
}

int VIHSprite::End()
{
    return 0x7FFFFFFF;
}

int VIHSprite::First(int i)
{
    int n = nodes[i].child;
    return n != -1 ? n : 0x7FFFFFFF;
}

int VIHSprite::Next(int i)
{
    int n = nodes[i].next;
    return n != -1 ? n : 0x7FFFFFFF;
}

int VIHSprite::Parent(int i)
{
    if (i)
        return 0x7FFFFFFF;
    return nodes[0].parent;
}

int VIHSprite::IsLeaf(int i)
{
    return nodes[i].child == -1;
}

int VIHSprite::SetNodeFixScale(int i, const VIVect3 &scale)
{
    nodes[i].size = scale;
    return 0;
}

int VIHSprite::GetNodeFixScale(int i, VIVect3 &scale)
{
    scale = nodes[i].size;
    return 0;
}

int VIHSprite::HasTripped(int i)
{
    return triggers[i].tripped;
}

int VIHSprite::ResetTrigger(int i)
{
    triggers[i].tripped = 0;
    return 0;
}

int VIHSprite::GetAttachSprite(int i) const
{
    return attachments[i].sprite;
}

int VIHSprite::GetAttachNode(int i) const
{
    return attachments[i].node;
}

int VIHSprite::GetNumAttach() const
{
    return attachments.Size();
}

int VIHSprite::IsPlaybackStopped(int i)
{
    return plays[i].type == 3;
}

int VIHSprite::GetPlayAnimation(int i)
{
    return plays[i].animation;
}

float VIHSprite::GetPlaySpeed(int i)
{
    return plays[i].speed;
}

float VIHSprite::GetPlayRate(int i)
{
    return plays[i].rate;
}

int VIHSprite::SetPlayRate(int i, float rate)
{
    plays[i].rate = rate;
    return PrecalcPlayback(i) < 0 ? -1 : 0;
}

template VIArray<VIHSpriteTrigger>::VIArray();
template VIPool<VIHSpriteAttachment>::VIPool();
template VIPool<VIHSpritePlay>::VIPool();
template VIPool<VIHSpritePlayNode>::VIPool();
template int VIPool<VIHSpritePlay>::Size() const;
template int VIPool<VIHSpriteAttachment>::Begin() const;

template int VIPool<VIHSpriteAttachment>::Clear();
template int VIPool<VIHSpritePlay>::Clear();
template int VIPool<VIHSpritePlayNode>::Clear();

int VIHSprite::Prev(int i)
{
    int p = 0x7FFFFFFF;
    if (!i)
        return p;
    else {
        int n = nodes[i].child;
        if (n != i) {
            p = n;
            while ((n = nodes[p].next) != i)
                p = n;
        }
        return n < 0 ? -1 : p;
    }
}
