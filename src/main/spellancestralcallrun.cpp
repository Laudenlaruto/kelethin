// SpellAncestralCall::run (unit main/SkillAncestralCall), on its own.
#include "skillbase.h"
#include "net.h"
#include "player.h"
#include "playergold.h"
#include "insphere.h"
#include "particle.h"
#include "vec.h"

void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir, float scale);
int P_StartLightning(Point3 from, Point3 to, int width, int depth, float amp, float jitter, unsigned int color);
void P_MoveLightning(int id, Point3 from, Point3 to, int alpha, int width);
void P_OpenParticleSystem(int id);
void P_CloseParticleSystem(int id);
void P_SetParticleSystemMatrix(int id, Matrix34 *m);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
Creature *netGetLocalObject(Creature *c);
void soundStopSound(int id);
void soundMakePersistant(int id);
extern int playersAlive[];
extern int nmPlayersAlive;
extern ParticleDef callParticle;



inline float distanceSq(const Point3 &a, const Point3 &b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
}

// While the caller raises his weapon, lightning comes down to him and to both his hands, each at its frame of the animation. All the time a
// dome of particles stands around him, and the players within reach glow.
void SpellAncestralCall::run(Point3 p, short heading)
{
    time += 0.016666666f;
    if (!called) {
        target->playerAdvanceAnimation(1.0f);
        if (!(target->animation.status & 0x20)) {
            for (int i = 0; i < 3; i++)
                lightning[i] = 0;
            if (target->spellSound != -1) {
                soundStopSound(target->spellSound);
                target->spellSound = -1;
            }
            target->action = PLAYER_IDLE;
            called = 1;
        } else {
            Point3 left, right;
            modelGetCharAttachmentPos(target->modelHeader, target->pos, target->heading, &target->animation, 0, &left, 0, 1.0f);
            modelGetCharAttachmentPos(target->modelHeader, target->pos, target->heading, &target->animation, 1, &right, 0, 1.0f);
            int times[3] = {23, 47, 47};
            Point3 to[3] = { p + Point3(0.0f, 0.0f, 0.0f), left, right };
            Point3 sky = p + Point3(0.0f, 0.0f, 360.0f);
            for (int i = 0; i < 3; i++) {
                if (frameNm - startFrame == times[i]) {
                    if (target->spellSound == -1 && i == 0) {
                        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_lightstart.anm"), target, 1.0f);
                        target->spellSound = soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_lightloop.anm"), target, 1.0f);
                        soundMakePersistant(target->spellSound);
                    }
                    if (i == 1)
                        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_lightstart.anm"), target, 1.0f);
                    if (!lightning[i])
                        lightning[i] = P_StartLightning(sky, to[i], 0x168, 5, 15.9f, 8.5f, 0x5E808080);
                }
                if (lightning[i])
                    P_MoveLightning(lightning[i], sky, to[i], 0x80, 0x168);
            }
        }
    }
    runEffect(target);
    int dust = 36;
    int more = rank * 9;
    int reach = skill->evaluateRampAtRank(3, rank) * 12;
    P_OpenParticleSystem(particles);
    Point3 v, at;
    Matrix34 m;
    matMakeTransYaw(&m, netGetLocalObject((Creature *)caster)->pos + Point3(0.0f, 0.0f, 24.0f), frameNm * 61);
    P_SetParticleSystemMatrix(particles, &m);
    for (int i = 0; i < dust + more; i++) {
        v = randomPoint(this);
        v *= 1.0f / sqrtf(dot(v, v));
        if (v.z < 0.0f)
            v.z = -v.z;
        at = v * reach;
        v = randomPoint(this) * 0.0f;
        P_AddParticle(&callParticle, &at, &v, 0.0f);
    }
    for (int i = 0; i < nmPlayersAlive; i++) {
        Player *q = (Player *)player[playersAlive[i]].creature;
        if (q != target && sqrtf(distanceSq(target->pos, q->pos)) < reach)
            runEffect(q);
    }
    P_CloseParticleSystem(particles);
    if (time > duration)
        delete this;
}
