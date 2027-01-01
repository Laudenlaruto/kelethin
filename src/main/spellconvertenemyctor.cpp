// SpellConvertEnemy's constructor (unit main/SkillConvertEnemy), on its own for the same reasons as spelldiseaseshieldctor.cpp.
#include "gameobject.h"
#include "player.h"
#include "list.h"
#include "vec.h"

void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);
int isBoss(GameObject *o);
int P_CreateParticleSystem();
extern int frameNm;
extern unsigned int syncRandState;

void objectGetSortedCreatureList(Point3 at, short heading, float range, float cone, ListHead *out, Creature *except);

SpellConvertEnemy::SpellConvertEnemy(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    ListHead found;
    int n = 0;
    startFrame = frameNm;
    int max = skill->evaluateRampAtRank(0, rank);
    angle = 0;
    time = 0;
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_convert.anm"), (GameObject *)caster, 1.0f);
    objectGetSortedCreatureList(caster->pos, caster->heading, 333.0f, 139.0f, &found, 0);
    for (ListNode *node = found.first; node && n < max; node = node->next) {
        Creature *v = (Creature *)node->object;
        if (!(v->flags & 0x01000000) && !isBoss((GameObject *)v) && v->flash.charmTime <= 0.0f) {
            listOnewayLink(&victims, LINKS(v), v);
            particles[n++] = P_CreateParticleSystem();
        }
    }
}

#include "matrixstruct.h"
struct ParticleDef;

extern ParticleDef convertP_008D6B90;
void P_AddParticle(ParticleDef *def, Point3 *pos, Point3 *vel, float life);
void P_OpenParticleSystem(int id);
void P_CloseParticleSystem(int id);
void P_SetParticleSystemMatrix(int id, Matrix34 *m);
void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);
void *blockAlloc(int size);
float icos(int a);
float isin(int a);

// The particles of the unit.
#include "particle.h"
extern ParticleDef convertP asm("convertP_008D6B90");
ParticleDef convertP(280, 186, 56, 125, 15, 19, 211, 63, 70.0f, 2.0f, 0.4f, 3, 1, 9, 0);
