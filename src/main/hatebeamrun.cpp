// HateBeam::msg_run (main/Innoruuk), on its own.
#define HATEBEAM_RUN            // its fields in innoruuk.h
#include "spells.h"
#include "gameobject.h"
#include "creature.h"
#include "innoruuk.h"
#include "light.h"
#include "list.h"
#include "vec.h"

int P_StartLightning(Point3 from, Point3 to, int width, int chainCount, float amp, float jitter, unsigned int color);
void P_MoveLightning(int id, Point3 from, Point3 to, int alpha, int width);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Point3 *at, Point3 *dir, float speed);
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);
void objectGetSortedCreatureList(Point3 at, short heading, float radius, float angle, ListHead *out, Creature *skip);
extern _worldHeader *world;
void *blockAlloc(int size);
extern float worldDifficulty;
extern Skill *skills[];

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

inline void lightSetRadius(Light *l, float radius)
{
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// `done` is never set, so the break is never taken, but the compiled code of three builds shows that the loop had it. Retail and the beta of
// 2003-10-29 (0x1FCE28 in retail): the step to the next enemy stands before the test and the loop is entered with a jump over it, the compiler's
// form for a loop with a break in its body. The final Return to Arms (Europe, -Os) is reproduced only with a test of a variable that is 0
// from the start: with `if (one != two)` or `if (0)` four instructions behind the loop stand in another order. The variable's name, its
// type and whether the test stands inside the `if` above it cannot be seen.
// Lightning from both hands of the one who casts it, three from each: onto an enemy near him, or into the ground before him while there is none. Whom it
// strikes gets the effect of hate.
void HateBeam::msg_run()
{
    if (frameNm < endFrame && segments.first) {
        Creature *c = (Creature *)segments.first->object;
        ListHead found;
        GameObject *one = 0;
        GameObject *two = 0;
        objectGetSortedCreatureList(c->pos, c->heading, 200.0f, 120.0f, &found, 0);
        bool done = false;
        for (ListNode *n = found.first; n; n = n->next) {
            GameObject *o = (GameObject *)n->object;
            if (c->isEnemy(o))
                one = two = o;
            if (done)
                break;
        }
        Point3 left;
        modelGetCharAttachmentPos(c->getModel(), c->pos, c->heading, &c->animation, 0, &left, 0, c->speedScale);
        Point3 right;
        modelGetCharAttachmentPos(c->getModel(), c->pos, c->heading, &c->animation, 1, &right, 0, c->speedScale);
        Point3 middle = left - right;
        middle *= 0.5f;
        middle += right;
        lightSetRadius(&light, (int)(isin(frameNm * 6000) * 6.0f) + 120);
        lightUpdatePosition(&light);
        Point3 to;
        if (one) {
            for (int i = 0; i < 3; i++) {
                if (beams[i])
                    P_MoveLightning(beams[i], left, one->pos + Point3(0.0f, 0.0f, one->height * 0.5f), 0x5E, -1);
                else
                    beams[i] = P_StartLightning(left, one->pos + Point3(0.0f, 0.0f, one->height * 0.5f), 0x226, 5, 7.999897f, 11.999721f, 0xFF000FDC);
            }
        } else {
            for (int i = 0; i < 3; i++) {
                if (beams[i]) {
                    to.x = icos(c->heading + (int)(eRand() % 11000) * 2 - 11000) * 200.0f * randf(this);
                    to.y = isin(c->heading + (int)(eRand() % 11000) * 2 - 11000) * 200.0f * randf(this);
                    to += c->pos;
                    to.z = worldFindHeight(world, to, 16.0f);
                    P_MoveLightning(beams[i], left, to, 0x5E, -1);
                } else {
                    to.x = icos(c->heading + (int)(eRand() % 11000) * 2 - 11000) * 200.0f * randf(this);
                    to.y = isin(c->heading + (int)(eRand() % 11000) * 2 - 11000) * 200.0f * randf(this);
                    to += c->pos;
                    to.z = worldFindHeight(world, to, 16.0f);
                    beams[i] = P_StartLightning(left, to, 0x226, 5, 7.999897f, 11.999721f, 0xFF000FDC);
                }
            }
        }
        if (two) {
            for (int i = 0; i < 3; i++) {
                if (beams2[i])
                    P_MoveLightning(beams2[i], right, two->pos + Point3(0.0f, 0.0f, two->height * 0.5f), 0x5E, -1);
                else
                    beams2[i] = P_StartLightning(right, two->pos + Point3(0.0f, 0.0f, two->height * 0.5f), 0x226, 5, 7.999897f, 11.999721f, 0xFF000FDC);
            }
        } else {
            for (int i = 0; i < 3; i++) {
                if (beams2[i]) {
                    to.x = icos(c->heading + (int)(eRand() % 11000) * 2 - 11000) * 200.0f * randf(this);
                    to.y = isin(c->heading + (int)(eRand() % 11000) * 2 - 11000) * 200.0f * randf(this);
                    to += c->pos;
                    to.z = worldFindHeight(world, to, 16.0f);
                    P_MoveLightning(beams2[i], right, to, 0x5E, -1);
                } else {
                    to.x = icos(c->heading + (int)(eRand() % 11000) * 2 - 11000) * 200.0f * randf(this);
                    to.y = isin(c->heading + (int)(eRand() % 11000) * 2 - 11000) * 200.0f * randf(this);
                    to += c->pos;
                    to.z = worldFindHeight(world, to, 16.0f);
                    beams2[i] = P_StartLightning(right, to, 0x226, 5, 7.999897f, 11.999721f, 0xFF000FDC);
                }
            }
        }
        if (one && !((Creature *)one)->checkIfSpellIsRunning(typeid(SpellHateEffect)))
            ((Creature *)one)->addSpell(new (blockAlloc(sizeof(SpellHateEffect))) SpellHateEffect(3, (int)worldDifficulty, (Creature *)one, 0, skills[30]));
        if (two && !((Creature *)two)->checkIfSpellIsRunning(typeid(SpellHateEffect)))
            ((Creature *)two)->addSpell(new (blockAlloc(sizeof(SpellHateEffect))) SpellHateEffect(3, (int)worldDifficulty, (Creature *)two, 0, skills[30]));
    } else {
        delete this;
    }
}
