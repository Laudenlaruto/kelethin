// SpellWizardBeam::run (unit main/SkillWizardBeam), on its own: the spell is declared here on creature.h's Spell.
#define POINT3_MEMBER_OPERATORS     // item.h: for every file, they change other functions (OniBall::msg_run)
#include "spells.h"
#include "creature.h"
#include "vec.h"
#include "balance.h"

struct Matrix33;
extern int frameNm;
void P_SplineTrail(int id, Point3 *pts, int n, float startFrac, float endFrac, int total);
void P_CircleTrail(int id, Point3 center, Point3 axis, float radius, int steps);
void P_GetSplineTrailPos(Point3 *pts, int n, float t, Point3 *pos, Point3 *tangent);
void P_HideTrail(int id);
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
unsigned int colorScale(float f, unsigned int color);
void modelGetShadowPos(_modelHeader *m, AnimationState *anim, Point3 at, short heading, int index, Point3 *out, float *outF,
                       Matrix33 *outM, float scale);

#include "skill.h"

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float w);

// Draw the squares the two searches cover; switched off. Inferred from the stack frame like the one in
// spelllightningweaponsrun.cpp, and listed in tools/fakematch_exceptions.txt.
static const int debugAreas = 0;

// Scales a to length 1.
static inline Point3 normalize(Point3 &a)
{
    a *= 1.0f / sqrtf(dot(a, a));
    return a;
}

static inline Point3 operator*(float s, Point3 a) { return Point3(a.x * s, a.y * s, a.z * s); }

// The smaller of two, by the EE's own instruction: retail runs it even where both values are known to be 1.0 (Camera::DisableZooming),
// which a minimum written in C++ would not survive.
static inline float minF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

static inline int minI(int a, int b) { return a < b ? a : b; }
static inline float distSq(const Point3 &a, const Point3 &b) { return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z); }
static inline float distXY(const Point3 &a, const Point3 &b) { return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }
static inline float random01(Spell *s) { return (int)s->eRand() * 0.0000152587890625f; }

void SpellWizardBeam::run(Point3 p, short heading)
{
    Point3 dir(icos(heading), isin(heading), 0.0f);
    Point3 side(dir.y, -dir.x, 0.0f);
    if (!started) {
        started = 1;
        for (int i = 0; i < 6; i++) {
            body[i] = dir * i * step;
            bodyVel[i] = Point3(0.0f, 0.0f, 0.0f);
        }
    }
    int range, armRange;
    Creature *target = 0;
    float dist = 0.0f;
    range = skill->evaluateRampAtRank(1, rank) * 12;
    armRange = skill->evaluateRampAtRank(3, rank) * 12;
    GameObject *found[64];
    Point3 center = p + body[5];
    if (debugAreas) {
        P_Line(Point3(range, 0.0f, range), Point3(range, range, 0.0f), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
        P_Line(Point3(range, 1.0f, range), Point3(range, range, 1.0f), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
        P_Line(Point3(range, 2.0f, range), Point3(range, range, 2.0f), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
        P_Line(Point3(range, 3.0f, range), Point3(range, range, 3.0f), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
    }
    objectFindInBox(center - Point3(range, range, 100000.0f), center + Point3(range, range, 100000.0f), found, 64);
    float best = range * range;
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (((Creature *)caster)->isEnemy(o)) {
            float d = distSq(o->pos, center);
            float flat = distXY(o->pos, p);
            if (d < best && flat < restStep * 5.0f) {
                target = (Creature *)o;
                best = d;
                dist = flat;
            }
        }
    }
    if (target) {
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_wbeam_hit.anm"), caster->pos, 1.0f);
        Point3 armDir[6];
        Point3 armSide[6];
        short turn = 0xFFFE / nm;
        for (int i = 0; i < nm; i++) {
            armDir[i].x = icos(frameNm * 600 + i * turn + target->heading);
            armDir[i].y = isin(frameNm * 600 + i * turn + target->heading);
            armDir[i].z = 0.0f;
            armSide[i].x = armDir[i].y;
            armSide[i].y = -armDir[i].x;
            armSide[i].z = 0.0f;
        }
        if (!armsStarted) {
            armsStarted = 1;
            for (int i = 0; i < nm; i++) {
                for (int j = 0; j < 4; j++) {
                    arm[i][j] = armDir[i] * j * step;
                    armVel[i][j] = Point3(0.0f, 0.0f, 0.0f);
                }
            }
        }
        if (debugAreas) {
            P_Line(Point3(armRange, 0.0f, armRange), Point3(armRange, armRange, 0.0f), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
            P_Line(Point3(armRange, 1.0f, armRange), Point3(armRange, armRange, 1.0f), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
            P_Line(Point3(armRange, 2.0f, armRange), Point3(armRange, armRange, 2.0f), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
            P_Line(Point3(armRange, 3.0f, armRange), Point3(armRange, armRange, 3.0f), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
        }
        GameObject *close[64];
        objectFindInBox(center - Point3(armRange, armRange, 100.0f), center + Point3(armRange, armRange, 100.0f), close, 64);
        Creature *near[6];
        float nearDist[6];
        for (int i = 0; i < 6; i++) {
            near[i] = 0;
            nearDist[i] = 0;
        }
        int count = 0;
        float reach = armRange * armRange;
        for (int i = 0; close[i]; i++) {
            GameObject *o = close[i];
            if (o != caster && o != target && (o->flags & 0x20) && ((Creature *)caster)->isEnemy(o)) {
                float d = distSq(o->pos, center);
                float flat = distXY(o->pos, center);
                if (d < reach && count < nm) {
                    near[count] = (Creature *)o;
                    nearDist[count] = flat;
                    count++;
                }
            }
        }
        Point3 aim = target->pos + Point3(0.0f, 0.0f, target->height * 0.5f);
        for (int i = 1; i < 6; i++)
            body[i] += (aim - (body[i] + p)) * powf(i * 0.2f, 3.0f);
        dist = minF(restStep * 5.0f, dist * 1.1f);
        step += (dist * 0.2f - step) * 0.05f;
        {
            unsigned int c = colorScale((isin(frameNm << 13) + 1.0f) * 0.25f + 0.8f, color);
            target->glow.r = c & 0xFF;
            target->glow.g = (c >> 8) & 0xFF;
            target->glow.b = (c >> 16) & 0xFF;
            target->glow.a = 16;
        }
        {
            unsigned int c = colorScale(isin(frameNm << 13) + 1.8f, color);
            target->glow.r2 = c & 0xFF;
            target->glow.g2 = (c >> 8) & 0xFF;
            target->glow.b2 = (c >> 16) & 0xFF;
            target->glow.pad = 16;
        }
        _modelHeader *model = target->getModel();
        int n = modelGetNmShadowPoints(model);
        if (n) {
            Point3 pts[10];
            float size;
            for (int i = 0; i < 10; i++)
                modelGetShadowPos(model, &target->animation, target->pos, target->heading, (int)eRand() % n, &pts[i], &size, 0, 1.0f);
            P_SplineTrail(trailF, pts, 10, 0.0f, 1.0f, 120);
        }
        for (int i = 0; i < count; i++) {
            Point3 to = near[i]->pos + Point3(0.0f, 0.0f, near[i]->height * 0.5f);
            for (int j = 1; j < 4; j++)
                arm[i][j] += (to - (arm[i][j] + target->pos + Point3(0.0f, 0.0f, target->height * 0.5f))) * powf(j * 0.33333334f, 3.0f);
            nearDist[i] = minF(armStep * 3.0f, nearDist[i] * 1.1f);
            ramp[i] += (nearDist[i] * 0.33333334f - ramp[i]) * 0.05f;
            {
                unsigned int c = colorScale((isin(frameNm << 13) + 1.0f) * 0.25f + 0.8f, color);
                near[i]->glow.r = c & 0xFF;
                near[i]->glow.g = (c >> 8) & 0xFF;
                near[i]->glow.b = (c >> 16) & 0xFF;
                near[i]->glow.a = 16;
            }
            {
                unsigned int c = colorScale(isin(frameNm << 13) + 1.8f, color);
                near[i]->glow.r2 = c & 0xFF;
                near[i]->glow.g2 = (c >> 8) & 0xFF;
                near[i]->glow.b2 = (c >> 16) & 0xFF;
                near[i]->glow.pad = 16;
            }
        }
        for (int i = count; i < nm; i++)
            ramp[i] += (armStep - ramp[i]) * 0.05f;
        for (int i = 0; i < nm; i++) {
            Point3 pts[4];
            for (int j = 0; j < 4; j++)
                pts[j] = arm[i][j] + target->pos + Point3(0.0f, 0.0f, target->height * 0.5f);
            P_SplineTrail(trailD[i], pts, 4, 0.0f, 1.0f, 120);
            Point3 wave[4];
            for (int j = 0; j < 4; j++) {
                int wide = minI(9, (3 - j) * 4);
                int angle = frameNm * -2324 + j * 17910;
                Point3 off = armSide[i] * wide * isin(angle);
                off.z = icos(angle);
                wave[j] = pts[j] + off;
            }
            P_SplineTrail(trailE[i], wave, 4, 0.0f, 1.0f, 120);
        }
        if (frameNm % 20 == 0) {
            int damage = spellDamage(skill->evaluateRampAtRank(0, rank), caster) * 0.33333334f;
            gameAttackResolver(target, caster, (float)damage, (float)damage + (float)damage * random01(this) * 0.2f, 100000, 0, 0, 256, 0, false);
        }
        for (int i = 0; i < count; i++) {
            if (frameNm % 20 == 0) {
                int damage = spellDamage(skill->evaluateRampAtRank(0, rank), caster) * 0.25f * 0.33333334f;
                gameAttackResolver(near[i], caster, (float)damage, (float)damage + (float)damage * random01(this) * 0.2f, 100000, 0, 0, 256, 0, false);
            }
        }
        for (int i = 0; i < nm; i++) {
            Point3 d = armDir[i] * ramp[i];
            for (int j = 1; j < 4; j++) {
                arm[i][j] += armVel[i][j];
                Point3 goal = arm[i][j - 1] + d;
                if (j < 3)
                    goal = (3.0f * goal + (arm[i][j + 1] + arm[i][j - 1]) * 0.5f) * 0.25f;
                armVel[i][j] += (goal - arm[i][j]) * 0.06044f;
                armVel[i][j] *= 0.855f;
                d = arm[i][j] - arm[i][j - 1];
                normalize(d);
                d *= ramp[i];
                arm[i][j] = arm[i][j - 1] + d;
            }
        }
    } else {
        step += (restStep - step) * 0.05f;
        P_HideTrail(trailF);
        for (int i = 0; i < nm; i++) {
            P_HideTrail(trailD[i]);
            P_HideTrail(trailE[i]);
        }
    }
    Point3 pts[6];
    for (int i = 0; i < 6; i++)
        pts[i] = body[i] + p;
    P_SplineTrail(trailA, pts, 6, 0.0f, 1.0f, 120);
    Point3 left[6];
    Point3 right[6];
    for (int i = 0; i < 6; i++) {
        float wide = minI(9, (5 - i) * 4);
        int angle = frameNm * -2324 + i * 17910;
        Point3 off = side * wide * isin(angle);
        off.z = icos(angle);
        left[i] = pts[i] + off;
        int angle2 = frameNm * -3224 + i * 17910;
        Point3 off2 = side * wide * isin(angle2);
        off2.z = icos(angle2);
        right[i] = pts[i] - off2;
    }
    P_SplineTrail(trailB, left, 6, 0.0f, 1.0f, 120);
    P_SplineTrail(trailC, right, 6, 0.0f, 1.0f, 120);
    for (int i = 0; i < 5; i++) {
        int age = frameNm - bolt[i].v;
        if (age < 30) {
            Point3 at, axis;
            P_GetSplineTrailPos(pts, 6, age * 0.033333335f, &at, &axis);
            P_CircleTrail(bolt[i].trail, at, axis, minF(5.0f, (30 - age) * 0.3f), 32);
        } else
            P_HideTrail(bolt[i].trail);
    }
    if ((frameNm & 7) == 0)
        bolt[(frameNm >> 3) % 5].v = frameNm;
    Point3 d = dir * step;
    for (int i = 1; i < 6; i++) {
        body[i] += bodyVel[i];
        Point3 goal = body[i - 1] + d;
        if (i < 5)
            goal = (3.0f * goal + (body[i + 1] + body[i - 1]) * 0.5f) * 0.25f;
        bodyVel[i] += (goal - body[i]) * 0.06044f;
        bodyVel[i] *= 0.855f;
        d = body[i] - body[i - 1];
        normalize(d);
        d *= step;
        body[i] = body[i - 1] + d;
    }
}
