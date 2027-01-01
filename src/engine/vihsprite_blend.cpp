// VIHSprite: the center that it turns about, on its way from one to another.
#include "../ptrint.h"
#include "vihsprite.h"
#include "viscene.h"
#include "vipicksegment.h"
#include "viraster_class.h"

int VIHSprite::BlendToCenterTransform(VIVect3 &center, const VIVect3 &turn, float size, const VIVect3 &place, int time, VIScene &scene)
{
    if (blendTime == 0 || scene.GetTime() - blendStart > blendTime) {
        centers[0] = centers[1];
        frames[0] = frames[1];
        centers[1] = center;
        frames[1].rotation.ConvertFrom(turn);
        frames[1].scale = size;
        blendTime = time;
        frames[1].position = place;
        blendStart = scene.GetTime();
    }
    return 0;
}

int VIHSprite::InterpTransAboutCenter(VIScene &scene, VIVect3 &at, VIHSpriteFrame &frame)
{
    if (blendTime == 0 || scene.GetTime() - blendStart > blendTime) {
        at = centers[1];
        frame = frames[1];
        blendTime = 0;
        return 0;
    }
    float part;
    if (blendTime == 0) {
        part = 1.0f;
    } else {
        part = (float)(int)(scene.GetTime() - blendStart) / blendTime;
        part = GREATER(part, 0.0f);
        part = LESSER(part, 1.0f);
    }
    if (blendTime == 0) {
        at = centers[1];
    } else {
        at = centers[1];
        at -= centers[0];
        at *= part;
        at += centers[0];
    }
    if (blendTime == 0) {
        frame = frames[1];
    } else {
        frame.rotation.Slerp(frames[0].rotation, frames[1].rotation, part);
        frame.scale = frames[0].scale + (frames[1].scale - frames[0].scale) * part;
        frame.position = frames[1].position;
        frame.position -= frames[0].position;
        frame.position *= part;
        frame.position += frames[0].position;
    }
    return 0;
}

int VIHSprite::PrecalcPlayback(int index)
{
    if (plays[index].speed != 0.0f) {
        if (plays[index].speed > 0.0f) {
            plays[index].duration = plays[index].rate * plays[index].speed * 0.001f;
            plays[index].step = 1.0f / plays[index].duration;
        } else {
            plays[index].duration = plays[index].rate * -plays[index].speed * 0.001f;
            plays[index].step = 1.0f / plays[index].duration;
        }
    } else {
        plays[index].duration = 0.0f;
        plays[index].step = 0.0f;
    }
    return 0;
}

int VIHSprite::CalcLODLevelIndex(VIPickSegment &segment, VIRaster &raster)
{
    VIVect3 at;
    at[0] = raster.GetModelView().row[3][0] - segment.start[0];
    at[1] = raster.GetModelView().row[3][1] - segment.start[1];
    at[2] = raster.GetModelView().row[3][2] - segment.start[2];
    float distance = at.Dot(at);
    int level = -1;
    for (int i = 0; i < lod.count; i++) {
        float limit = lod.distances[i];
        if (distance < limit * limit)
            break;
        level++;
    }
    return level;
}
