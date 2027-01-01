// VIRadialFloraSystem::CreateFloraInsts: the plants of a swatch, on the triangles of the ground, by chance but always the same.
#define VIVECT3_CROSS
#define VIMATRIX44_ASSIGN
#include "../ptrint.h"
#include "viscenefilter.h"
#include "viscene.h"

extern "C" {
int rand();
void srand(unsigned int seed);
float atan2f(float y, float x);
}

#define PI 3.14159265f
#define MOST 500                // plants in a swatch
#define CHANCE 1023             // the greatest of rand() & CHANCE

static inline void Cross(VIVect3 &out, const VIVect3 &a, const VIVect3 &b)
{
    out.x = a.y * b.z - a.z * b.y;
    out.y = -a.x * b.z + a.z * b.x;
    out.z = a.x * b.y - a.y * b.x;
}

static inline void Scale(VIVect3 &out, const VIVect3 &v, float s)
{
    out.x = v.x * s;
    out.y = v.y * s;
    out.z = v.z * s;
}

int VIRadialFloraSystem::CreateFloraInsts(int index)
{
    VIVect3 at;
    VIVect3 hpr;
    VIQueryTriList list;
    VIRadialFloraFilter filter;
    VIVect3 a;
    VIVect3 b;
    VIVect3 cross;
    VIVect3 normal;
    VIArray<VIRadialFloraInst> made;
    int i;
    int j;

    VIRadialFloraSwatch *swatch = swatches[index];
    srand(swatch->location.cell[0] * 100 + swatch->location.cell[1]);
    VIZone &zone = scene->world.zones[swatch->location.zone];
    VIZoneRadialFlora &flora = zone.flora;
    if (!zone.flora.sets.size)
        return 0;
    if (made.Init(MOST) < 0)
        return -1;
    int count = 0;
    if (list.Init(100, swatch->box, VIVect3(0.0f, 1.0f, 0.0f), 30.0f) < 0)
        return -1;
    if (scene->QueryIntersection(swatches[index]->box, filter, list) < 0)
        return -1;
    for (i = 0; i < list.Size() && count < MOST; i++) {
        int set = list[i].material;
        if (set == -1)
            continue;
        a = list[i].b;
        a -= list[i].a;
        b = list[i].c;
        b -= list[i].a;
        cross = b ^ a;
        normal = cross;
        normal.Normalize();
        int number = (int)(cross.Dot(normal) * 0.5f * flora.sets[set].density);
        for (j = 0; j < number && count < MOST; j++) {
            float pick = (rand() & CHANCE) / (float)CHANCE;
            int kind;
            int low = flora.sets[set].first;
            int high = low + flora.sets[set].count - 1;
            while (low <= high) {
                kind = (low + high) >> 1;
                if (pick >= flora.dists[kind].low && pick < flora.dists[kind].high)
                    break;
                if (pick >= flora.dists[kind].high)
                    low = kind + 1;
                else
                    high = kind - 1;
            }
            int model = flora.dists[kind].model;
            made[count].buffer = flora.models[model].buffer;
            made[count].texture = flora.models[model].texture;
            float size = flora.dists[kind].size * (1.0f + flora.dists[kind].spread - flora.dists[kind].spread * (rand() & CHANCE) / (float)CHANCE * 2.0f);
            size = GREATER(size, 0.0f);
            hpr[0] = (rand() & CHANCE) * (2.0f * PI) / (float)CHANCE;
            if (flora.dists[kind].flags & 1) {
                a.HPR(hpr[0], 0.0f, 0.0f);
                Cross(b, normal, a);
                b.Normalize();
                Cross(a, b, normal);
                hpr[1] = -atan2f(a.y, sqrtf(1.0f - a.y * a.y));
                hpr[2] = atan2f(b.y, sqrtf(1.0f - b.y * b.y));
            } else {
                hpr[1] = 0.0f;
                hpr[2] = 0.0f;
            }
            float u = (rand() & CHANCE) / (float)CHANCE;
            float v = (rand() & CHANCE) / (float)CHANCE;
            if (u + v > 1.0f) {
                u = 1.0f - u;
                v = 1.0f - v;
            }
            Scale(at, list[i].a, 1.0f - u - v);
            at.AddScaled(list[i].b, u);
            at.AddScaled(list[i].c, v);
            made[count].matrix.Transform(hpr, size, at);
            made[count].matrix.Mul(flora.models[model].sphere.c, made[count].sphere.c);
            made[count].sphere.r = size * flora.models[model].sphere.r;
            count++;
        }
    }
    if (swatch->plants.Init(count) < 0)
        return -1;
    for (i = 0; i < count; i++)
        swatch->plants[i] = made[i];
    srand((int)scene->GetTime());
    return 0;
}
