// SpellDiseaseTrail::run (unit main/SkillDiseaseTrail), on its own: retail has DiseaseTrail's constructor inlined in it (see
// spelldiseasetrailctor.cpp).
#include "skillobjects.h"
#include "spells.h"
#include "gameobject.h"
#include "insphere.h"
#include "particle.h"
#include "vec.h"

extern ParticleDef diseaseTrailParticle1, diseaseTrailParticle2, diseaseTrailParticle3;

inline DiseaseTrail::DiseaseTrail(int r, Point3 p, Point3 dir, GameObject *owner, Skill *s) : GameObject(p, 0, 0)
{
    flags |= 0x4421F;
    if (owner)
        listOnewayLink(&source, LINKS(owner), owner);
    skill = s;
    rank = r;
    pos = p;
    radius = 33.0f;
    height = 36.0f;
    objectUpdateInGrid(this);
    end = dir;
    endFrame = frameNm + skill->evaluateRampAtRank(1, rank) * 60;
    objectAddToRunList(this);
}

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float w);

// Marks the end of the trail; switched off. Inferred from the stack frame like the one in firestormrun.cpp.
static const int debugAreas = 0;

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
}

template <class T> inline float randf(T *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// Complete and identical to retail with the switched-off marks: retail's frame has 16 bytes at sp+0 for stack arguments though no
// call here has any, and 64 unused bytes at sp+0xE0 between the last loop's vectors and the arguments of DiseaseTrail's
// constructor. Without the marks 15 instructions and 41 registers differ.
// Particles between the last piece of the trail and p; when p is far enough from it a new piece is laid there.
void SpellDiseaseTrail::run(Point3 p, short heading)
{
    if (frameNm < end) {
        for (int i = 0; i < 1; i++) {
            float f = randf(this);
            Point3 start(p.x * f + at.x * (1.0f - f), p.y * f + at.y * (1.0f - f), p.z * f + at.z * (1.0f - f));
            Point3 off;
            inSphere(this, &off);
            start += off * 10.0f;
            Point3 v;
            inSphere(this, &v);
            v *= 6.0f;
            P_AddParticle(&diseaseTrailParticle1, &start, &v, 0.0f);
        }
        for (int i = 0; i < 1; i++) {
            float f = randf(this);
            Point3 start(p.x * f + at.x * (1.0f - f), p.y * f + at.y * (1.0f - f), p.z * f + at.z * (1.0f - f));
            Point3 off;
            inSphere(this, &off);
            start += off * 10.0f;
            Point3 v;
            inSphere(this, &v);
            v *= 6.0f;
            P_AddParticle(&diseaseTrailParticle2, &start, &v, 0.0f);
        }
        for (int i = 0; i < 2; i++) {
            float f = randf(this);
            Point3 start(p.x * f + at.x * (1.0f - f), p.y * f + at.y * (1.0f - f), p.z * f + at.z * (1.0f - f));
            Point3 off;
            inSphere(this, &off);
            start += off * 10.0f;
            Point3 v;
            inSphere(this, &v);
            v *= 12.0f;
            P_AddParticle(&diseaseTrailParticle3, &start, &v, 0.0f);
        }
        if (debugAreas) {
            P_Line(Point3(p.x - 36.0f, p.y, p.z), Point3(p.x + 36.0f, p.y, p.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
            P_Line(Point3(p.x, p.y - 36.0f, p.z), Point3(p.x, p.y + 36.0f, p.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
        }
        if (sqrtf(distanceSq(at, p)) > 36.0f && (p.x - at.x) * (p.x - at.x) + (p.y - at.y) * (p.y - at.y) > 1024.189f) {
            listDestroy(&trail);
            DiseaseTrail *t = new (blockAlloc(sizeof(DiseaseTrail))) DiseaseTrail(rank, at, p, caster, skill);
            if (t)
                listOnewayLink(&trail, LINKS(t), t);
            at = p;
        }
    } else {
        delete this;
    }
}
