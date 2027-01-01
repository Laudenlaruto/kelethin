// VIScene: how much light comes in from outdoors where the camera is, and the next buffer of colours of its lighting.
#include "vipicksegment.h"
#include "viscene.h"
#include "vicamera.h"
#include "viscenefilter.h"

int VIScene::CalcOutdoorsIntensity(VICamera &camera)
{
    VIVect3 from;
    VIVect3 to;
    VIPickSegment segment;
    VISceneOutdoorsFilter filter;
    from = camera.location;
    to = from;
    to[1] -= 15.0f;
    segment.Init(from, to);
    if (Pick(segment, filter)) {
        if (soundTrack.outdoorsTime) {
            float step = (int)(time - soundTrack.outdoorsTime) * 0.001f * 0.2f;
            float change = segment.GetHitColor().a - soundTrack.outdoors;
            change = change < -step ? -step : change;
            change = change > step ? step : change;
            soundTrack.outdoorsTime = time;
            soundTrack.outdoors += change;
        } else {
            soundTrack.outdoors = segment.GetHitColor().a;
            soundTrack.outdoorsTime = time;
        }
    }
    return 0;
}

int VIScene::GetNextColorBuffer()
{
    if (lighting != -1) {
        VIArray<int> &buffers = staticLightings[lighting]->buffers;
        lightingBuffer++;
        if (lightingBuffer < buffers.size)
            return buffers[lightingBuffer];
        return -1;
    }
    return -1;
}
