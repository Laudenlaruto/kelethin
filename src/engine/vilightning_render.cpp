// VILightning: where it goes, how it changes, and drawing it.
#include "../ptrint.h"
#include "vilightning.h"
#include "vimaterial.h"
#include "viraster_class.h"

extern "C" {
int rand(void);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
}

extern ptrint sMaterialHandle_0118F2B4;

void VILightning::SetLocation(const VIVect3 &from, const VIVect3 &to)
{
    VIVect3 side;
    VIVect3 up(0.0f, 1.0f, 0.0f);
    VIVect3 way;
    start = from;
    end = to;
    way = to;
    way -= from;
    side = up ^ way;
    up = way ^ side;
    side.Normalize();
    up.Normalize();
    way.Normalize();
    matrix.row[0].x = side.x;
    matrix.row[0].y = side.y;
    matrix.row[0].z = side.z;
    matrix.row[0].w = 0.0f;
    matrix.row[1].x = up.x;
    matrix.row[1].y = up.y;
    matrix.row[1].z = up.z;
    matrix.row[1].w = 0.0f;
    matrix.row[2].x = way.x;
    matrix.row[2].y = way.y;
    matrix.row[2].z = way.z;
    matrix.row[2].w = 0.0f;
    matrix.row[3].x = 0.0f;
    matrix.row[3].y = 0.0f;
    matrix.row[3].z = 0.0f;
    matrix.row[3].w = 1.0f;
}

void VILightning::Update(int ms)
{
    int i;
    time -= ms;
    traceTime = GREATER(traceTime - ms, 0);
    if (time <= 0) {
        for (i = 1; i < 4; i++)
            if (i < boltCount)
                bolts[i].Reset();
        time = GREATER(rand() % 351, 70);
        boltCount = rand() % (maxBranchCount + 1) + 1;
        if (boltCount == 1)
            time >>= 2;
    }
    for (i = 0; i < boltCount; i++) {
        if (i == 0)
            bolts[0].Update(ms, start, end, matrix);
        else
            bolts[i].Update(ms, bolts[0].points[i * 3], end, matrix);
    }
    brightness = charge;
    charge = GREATER(charge - ms * 5 * 0.001f, 0.0f);
}

void VILightning::Render(VIRaster &raster)
{
    int i;
    raster.SetMaterial(sMaterialHandle_0118F2B4);
    if (traceTime == 0) {
        trace = (trace + 1) % 3;
        traceTime = 30;
        traceCount = LESSER(traceCount + 1, 3);
    }
    Trace &newest = traces[trace];
    newest.count = boltCount;
    for (i = 0; i < boltCount; i++)
        memcpy(newest.points[i], bolts[i].points, sizeof(bolts[i].points));
    for (i = 0; i < traceCount; i++) {
        Trace &old = traces[(trace - i + 3) % 3];
        for (int j = 0; j < old.count; j++)
            RenderBoltVertices(raster, old.points[j], 3 - i);
    }
}
