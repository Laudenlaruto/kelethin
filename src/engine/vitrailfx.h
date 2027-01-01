// VITrailFx: the trail behind a weapon: pairs of points that fade.
#ifndef VITRAILFX_H
#define VITRAILFX_H

#include "../ptrint.h"
#include "vimath.h"
#include "vicolor.h"
#include "vilist.h"

class VICamera;
class VIDictionary;
class VIRaster;

class VITrailFx : public VILNode {
public:
    struct SEGMENT : public VILNode {
        void Fade(float life)
        {
            float alpha = 1.0f - age / life;
            alpha = GREATER(alpha, 0.0f);
            alpha = LESSER(alpha, 1.0f);
            colors[0].a = alpha;
            colors[1].a = alpha;
        }

        VIVect3 edges[2];       // 0x10
        VIColor32F colors[2];   // 0x28
        float age;              // 0x48
    };

    VITrailFx();
    ~VITrailFx();
    int Init(long now, int count, float newLife);
    int Clear();
    int AddSegment(const VIVect3 &a, const VIVect3 &b, const VIColor32F &color);
    int AddSegment(const VIVect3 &a, const VIVect3 &b, const VIColor32F &colorA, const VIColor32F &colorB);
    void ClearSegmentsForward(SEGMENT *first);
    int Update(long now);
    int Render(VIRaster &raster, VICamera &camera);

    long time;                  // 0x10
    float life;                 // 0x18
    VILList segments;           // 0x1C
    VILList unused;             // 0x28
    SEGMENT *pool;              // 0x34
};

#endif
