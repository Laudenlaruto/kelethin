// DiseaseBolt (main/DiseaseBolt).
#include "skillobjects.h"
#include "gameobject.h"
#include "list.h"
#include "vec.h"
#include "attribute.h"
#include "insphere.h"
#include "balance.h"


void objectAddToRunList(GameObject *o);
void objectGetSortedCreatureList(Point3 at, short heading, float a, float b, ListHead *out, Creature *except);

class Skill;

// A skull that flies at 350 along its heading for 300 frames, homing in on the first enemy of its caster within range.
DiseaseBolt::DiseaseBolt(short h, int rank, Point3 at, GameObject *owner, Skill *skill) : Projectile(at, owner, 0)
{
    heading = h;
    vel.z = 0;
    vel.x = icos(h) * 350.0f;
    vel.y = isin(heading) * 350.0f;
    this->rank = rank;
    if (owner)
        listOnewayLink(&source, &owner->list00, owner);
    this->skill = skill;
    endFrame = frameNm + 300;
    f74 = frameNm + 10;
    spent = 0;
    if (owner) {
        ListHead list;
        objectGetSortedCreatureList(pos, heading, 279.999878f, 60.0f, &list, 0);
        for (ListNode *n = list.first; n; n = n->next) {
            Creature *c = (Creature *)n->object;
            if (((Creature *)owner)->isEnemy(c)) {
                listOnewayLink(&target, &c->list00, c);
                break;
            }
        }
    }
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_de_disbolt.anm"), this, 1.0f);
}

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// The bolt hits anything its caster is an enemy of (or anything, without a caster) once; it poisons with disease
// (status 0x26) for the skill's damage and hurts for up to 20% more.
void DiseaseBolt::msg_collision(GameObject *other)
{
    if (spent)
        return;
    if (source.first) {
        if (!((Creature *)source.first->object)->isEnemy(other))
            return;
    } else if (!(other->flags & 0x20)) {
        spent = 1;
    }
    if (other->flags & 0x40) {
        if ((int)eRand() < 0)
            return;
    } else if ((other->flags & 0x20) && (((Creature *)other)->flags64 & 0x200)) {
        return;
    }
    int damage = spellDamage(skill->evaluateRampAtRank(0, rank, &owner), source.first ? source.first->object : 0);
    item::description d;
    setAttribute(&d, 0x26, damage, damage, 0);
    float least = damage;
    gameAttackResolver(other, source.first ? (GameObject *)source.first->object : 0, least, least + least * randf(this) * 0.2f, 100000, 0, 0, 0,
                       &d, false);
    spent = 1;
}

extern ParticleDef diseaseParticle1, diseaseParticle2, diseaseParticle3;

// Leaves a trail of particles, turns to its target as fast as the skill's rank lets it, and flies on. It bursts when it hits the
// ground, has hit somebody and flies into something else, or when its time is over.
void DiseaseBolt::msg_run()
{
    Point3 v, at;
    for (int i = 0; i < 5; i++) {
        inSphere(this, &at);
        at *= 10.0f;
        at += pos;
        inSphere(this, &v);
        v *= 16.0f;
        P_AddParticle(&diseaseParticle1, &at, &v, 0.0f);
    }
    for (int i = 0; i < 5; i++) {
        inSphere(this, &at);
        at *= 15.0f;
        at += pos;
        inSphere(this, &v);
        v *= 5.0f;
        P_AddParticle(&diseaseParticle2, &at, &v, 0.0f);
    }
    for (int i = 0; i < 6; i++) {
        inSphere(this, &at);
        at *= 15.0f;
        at += pos;
        inSphere(this, &v);
        v *= 5.0f;
        P_AddParticle(&diseaseParticle3, &at, &v, 0.0f);
    }
    if (this->target.first && f74 < frameNm) {
        int most = skill->evaluateRampAtRank(1, rank, &owner) * 0xB6;
        GameObject *target = (GameObject *)this->target.first->object;
        int turn = iatan2(target->pos.y - pos.y, target->pos.x - pos.x) - heading;
        if ((turn < 0 ? -turn : turn) < most)
            heading += turn;
        else if (turn > 0)
            heading += most;
        else
            heading -= most;
        vel.x = icos(heading) * 350.0f;
        vel.y = isin(heading) * 350.0f;
        vel.z = 0.0f;
    }
    int bumped = move(vel);
    if ((bumped & 2) && spent)
        endFrame = 0;
    if (bumped & 1)
        endFrame = 0;
    if (frameNm < endFrame)
        return;

    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_de_disbolt_hit.anm"), this, 1.0f);
    addEffect(0xC, pos);
    for (int i = 0; i < 10; i++) {
        inSphere(this, &at);
        at *= 10.0f;
        at += pos;
        inSphere(this, &v);
        v *= 96.0f;
        P_AddParticle(&diseaseParticle1, &at, &v, 0.0f);
        inSphere(this, &at);
        at *= 15.0f;
        at += pos;
        inSphere(this, &v);
        v *= 30.0f;
        P_AddParticle(&diseaseParticle2, &at, &v, 0.0f);
        inSphere(this, &at);
        at *= 15.0f;
        at += pos;
        inSphere(this, &v);
        v *= 30.0f;
        P_AddParticle(&diseaseParticle3, &at, &v, 0.0f);
    }
    delete this;
}

// A green-lit skull, turned a quarter and a bit from the bolt's heading.
void DiseaseBolt::msg_draw()
{
    Matrix34 m;
    matMakeTransYawScale(&m, pos, heading + 0x40E4, 1.0f);
    short color[4];
    color[0] = 7;
    color[1] = 0x11;
    color[2] = 7;
    color[3] = 0;
    lightSetAmbientColor(color);
    _modelHeader *vif = (_modelHeader *)lumpFindResource("fx.lmp", "skull.vif");
    _texture *tex = (_texture *)lumpFindResource("fx.lmp", "skull.tex");
    modelDraw(vif, tex, 3, pos, &m, 0, -1, 0, 0);
    lightResetOptionalParams();
}

// The particles of the unit.
#include "particle.h"
ParticleDef diseaseParticle1(110, 100, 23, 241, 8, 40, 16, 5, 35.0f, 16.0f, 0.0f, 0, 0, 6, 0);
ParticleDef diseaseParticle2(78, 80, 30, 50, 78, 66, 30, 5, 28.0f, 50.0f, -2.0f, 2, 0, 9, 0);
ParticleDef diseaseParticle3(0, 0, 0, 72, 36, 25, 20, 125, 12.0f, 1.0f, 0.0f, 2, 0, 9, 0);
