// srs/VITrailFx: the segments of a trail, and drawing them all.
#include "vicolor.h"
#include "vilist.h"
#include "vimath.h"
#include "vitrailfx.h"

class VIRaster;
class VICamera;

int VITrailFx::AddSegment(const VIVect3 &a, const VIVect3 &b, const VIColor32F &color)
{
    SEGMENT *segment;
    while ((segment = (SEGMENT *)unused.RemHead()) == 0)
        ClearSegmentsForward((SEGMENT *)segments.tailPred);
    segments.AddHead(segment);
    segment->edges[0] = a;
    segment->edges[1] = b;
    segment->colors[0] = color;
    segment->colors[1] = color;
    segment->age = 0.0f;
    return 0;
}

int VITrailFx::AddSegment(const VIVect3 &a, const VIVect3 &b, const VIColor32F &colorA, const VIColor32F &colorB)
{
    SEGMENT *segment;
    while ((segment = (SEGMENT *)unused.RemHead()) == 0)
        ClearSegmentsForward((SEGMENT *)segments.tailPred);
    segments.AddHead(segment);
    segment->edges[0] = a;
    segment->edges[1] = b;
    segment->colors[0] = colorA;
    segment->colors[1] = colorB;
    segment->age = 0.0f;
    return 0;
}

extern VILList sActiveTrailFx;
extern VILList sInactiveTrailFx;
extern VILList sFreeTrailFx;

void VITrailFxRender(long now, VIRaster &raster, VICamera &camera)
{
    VITrailFx *trail;
    for (trail = (VITrailFx *)sActiveTrailFx.head; trail->next; trail = (VITrailFx *)trail->next) {
        if (trail->Update(now) > 0)
            trail->Render(raster, camera);
    }
    VITrailFx *next;
    for (trail = (VITrailFx *)sInactiveTrailFx.head; trail->next; trail = next) {
        next = (VITrailFx *)trail->next;
        if (trail->Update(now) <= 0) {
            trail->Remove();
            sFreeTrailFx.AddTail(trail);
        } else {
            trail->Render(raster, camera);
        }
    }
}

// Segments get older; the ones behind the first that is too old go.
int VITrailFx::Update(long now)
{
    float passed = (int)(now - time) * 0.001f;
    time = now;
    for (SEGMENT *segment = (SEGMENT *)segments.head; segment->next; segment = (SEGMENT *)segment->next) {
        segment->age += passed;
        if (segment->age >= life) {
            SEGMENT *before = (SEGMENT *)segment->prev;
            if (before->prev) {
                if (before->age >= life) {
                    ClearSegmentsForward(segment);
                    break;
                }
            } else {
                ClearSegmentsForward(segment);
                break;
            }
        }
    }
    return segments.head->next != 0;
}

void VITrailFx::ClearSegmentsForward(SEGMENT *first)
{
    SEGMENT *segment = first;
    SEGMENT *next;
    do {
        next = (SEGMENT *)first->next;
        segment->Remove();
        unused.AddTail(segment);
        segment = next;
    } while (segment->next);
}
