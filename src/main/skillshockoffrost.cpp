// SkillShockOfFrost (main/SkillShockOfFrost).
#include "skillobjects.h"
#include "skill.h"
#include "vec.h"
#include "balance.h"

#include "shockoffrost.h"
// Starts a shock of frost at `at`, facing `heading`.
Spell *SkillShockOfFrost::cast(int rank, Creature *c, Point3 at, short heading)
{
    new (blockAlloc(sizeof(ShockOfFrost))) ShockOfFrost(at, heading, rank, (GameObject *)c, this);
    return 0;
}

void SkillShockOfFrost::getRankDescription(unsigned short *buf, int level)
{
    int x = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int y = evaluateRampAtRank(1, level);
    int z = spellDamage(evaluateRampAtRank(2, level), spellReader);
    float t;
    if (y != 0) {
        unsigned short *s = textGetString("shockoffrost_rankdesc2");
        float fx = (float)x;
        float r1;
        float fz;
        float fy;
        float r2;
        t = fx + fx * 0.2f;
        r1 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        fz = (float)z;
        fy = (float)y;
        t = fz + fz * 0.2f;
        r2 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        usprintf(buf, s, fx, r1, fy, fz, r2, 0, 0, 0);
    } else {
        unsigned short *s = textGetString("shockoffrost_rankdesc1");
        float fx = (float)x;
        float r1;
        t = fx + fx * 0.2f;
        r1 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        usprintf(buf, s, fx, r1, 0, 0, 0, 0, 0, 0);
    }
}
