// VIParticleEmitter: the space that its particles can reach.
#define VIMATRIX44_CTOR

#define PI 3.14159265f
#include "../ptrint.h"
#include "viparticlesystem.h"

static inline float Least(float a, float b) { return LESSER(a, b); }

static inline void Raise(VIVect3 &v, float by) { v.x += by; v.y += by; v.z += by; }
static inline void Lower(VIVect3 &v, float by) { v.x -= by; v.y -= by; v.z -= by; }

void VIParticleEmitter::RecomputeStaticBBox()
{
    staticBounds.min.Set(0.0f, 0.0f, 0.0f);
    staticBounds.max.Set(0.0f, 0.0f, 0.0f);
    float longest = attributes.lifespan + __builtin_fabsf(attributes.lifespanVar);
    float fastest = attributes.velocity + __builtin_fabsf(attributes.velocityVar);
    float size = GREATER(attributes.endSize + __builtin_fabsf(attributes.endSizeVar), attributes.startSize + __builtin_fabsf(attributes.startSizeVar)) * 0.5f;
    VIMatrix44 rotation;
    VIVect3 from;
    VIVect3 way;
    VIVect3 oldFrom;
    VIVect3 oldWay;
    float range = longest * fastest;
    float signs[4] = { -1.0f, -0.33f, 0.33f, 1.0f };
    for (int i = 0; i < 12; i++) {
        way = attributes.nozzleAxis;
        way *= range;
        from.x = 0.0f;
        from.y = 0.0f;
        from.z = 0.0f;
        if (attributes.nozzleHprVarSet) {
            oldWay = way;
            switch (i % 3) {
            case 0:
                rotation.RotateHPR(VIVect3(Least(PI, attributes.nozzleHprVar.x) * signs[i & 3], 0.0f, 0.0f));
                break;
            case 1:
                rotation.RotateHPR(VIVect3(0.0f, Least(PI, attributes.nozzleHprVar.y) * signs[i & 3], 0.0f));
                break;
            case 2:
                rotation.RotateHPR(VIVect3(0.0f, 0.0f, Least(PI, attributes.nozzleHprVar.z) * signs[i & 3]));
                break;
            }
            rotation.Mul(oldWay, way);
        }
        if (attributes.outerHprVarSet | attributes.outerOffsetSet) {
            oldFrom = from;
            oldFrom += attributes.outerOffset;
            oldWay = way;
            switch ((i + 4) % 3) {
            case 0:
                rotation.RotateHPR(VIVect3(Least(PI, attributes.outerHprVar.x) * signs[i & 3], 0.0f, 0.0f));
                break;
            case 1:
                rotation.RotateHPR(VIVect3(0.0f, Least(PI, attributes.outerHprVar.y) * signs[i & 3], 0.0f));
                break;
            case 2:
                rotation.RotateHPR(VIVect3(0.0f, 0.0f, Least(PI, attributes.outerHprVar.z) * signs[i & 3]));
                break;
            }
            rotation.Mul(oldFrom, from);
            rotation.Mul(oldWay, way);
        }
        if (attributes.innerHprVarSet | attributes.innerOffsetSet) {
            oldFrom = from;
            oldFrom += attributes.innerOffset;
            oldWay = way;
            switch ((i + 8) % 3) {
            case 0:
                rotation.RotateHPR(VIVect3(Least(PI, attributes.innerHprVar.x) * signs[i & 3], 0.0f, 0.0f));
                break;
            case 1:
                rotation.RotateHPR(VIVect3(0.0f, Least(PI, attributes.innerHprVar.y) * signs[i & 3], 0.0f));
                break;
            case 2:
                rotation.RotateHPR(VIVect3(0.0f, 0.0f, Least(PI, attributes.innerHprVar.z) * signs[i & 3]));
                break;
            }
            rotation.Mul(oldFrom, from);
            rotation.Mul(oldWay, way);
        }
        VIVect3 end = from + way;
        staticBounds.min.x = LESSER(staticBounds.min.x, end.x);
        staticBounds.min.y = LESSER(staticBounds.min.y, end.y);
        staticBounds.min.z = LESSER(staticBounds.min.z, end.z);
        staticBounds.max.x = GREATER(end.x, staticBounds.max.x);
        staticBounds.max.y = GREATER(end.y, staticBounds.max.y);
        staticBounds.max.z = GREATER(end.z, staticBounds.max.z);
        staticBounds.min.x = LESSER(staticBounds.min.x, from.x);
        staticBounds.min.y = LESSER(staticBounds.min.y, from.y);
        staticBounds.min.z = LESSER(staticBounds.min.z, from.z);
        staticBounds.max.x = GREATER(from.x, staticBounds.max.x);
        staticBounds.max.y = GREATER(from.y, staticBounds.max.y);
        staticBounds.max.z = GREATER(from.z, staticBounds.max.z);
    }
    Lower(staticBounds.min, size);
    Raise(staticBounds.max, size);
}
