// Savepoint::msg_run (main/Container), on its own.
#include "gameobject.h"
#include "attribute.h"          // as in container.cpp; without it seven instructions take other registers (0x215410..0x21544C)
#include "math3d.h"
#include "particle.h"
#include "light.h"
#include "net.h"
#include "vec.h"
#include "insphere.h"

extern int nmPlayersAlive;
extern char MC_LastModeSuccessful;
extern short gameDeathTimerSingle[4];
extern signed char netForceLocalUpdate;
extern ParticleDef saveParticle, saveParticle2;
int MC_GetAsyncMode();
int netGetLocalPlayerNm(int n);
void MC_SaveCheckPoint(int a, int b, int c);
void msgHudSavePoint(Savepoint *s);
int gameCheckNoSaveZone();
void playerRaisePlayer(int who, Point3 at);
void enumerateAlivePlayers();
void coreStartSwitchScene(int scene);
void hudSetInfoMessage(unsigned short *text, int time, int a, char b);
void matRot(Matrix33 *m, int axis, short ang);
int modelGetNmShadowPoints(_modelHeader *m);
void modelGetShadowPos(_modelHeader *m, AnimationState *a, Point3 at, short heading, int n, Point3 *pos, float *spin, Matrix33 *mat, float f);

// How far a light reaches.
static inline void lightSetRadius(Light *l, float radius)
{
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// A random number from 0 to 1.
static inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// The savepoint. While the game is saved at it (saving) the crystal rises and for four frames (burstFrame) a ring of sparks flies from it; lit
// (litFrames) it turns and its light breathes, or it throws up particles once it has saved by itself. Every eighth frame it looks who stands
// on it: a dead player is raised beside the others, and when all are there (and were away since the last time) the game is saved.
void Savepoint::msg_run()
{
    active = objectActiveProcessing(this, active, 480);
    if (saving) {
        if (MC_LastModeSuccessful) {
            msgHudSavePoint(this);
            MC_LastModeSuccessful = 0;
        } else if (!MC_GetAsyncMode()) {
            saving = 0;
        }
        if (burstFrame) {
            if (!litFrames) {
                animAdd(&anim, (AnimationHeader *)lumpFindResource("savepnt.lmp", "rise.anm"), 4);
                parts = modelGetActiveChunks((_modelHeader *)resources[1].anim, 1);
                litFrames = 1;
            }
            if (burstFrame == 1)
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_lvl_save.anm"), this, 1.0f);
            if (burstFrame) {
                Matrix33 m;
                Point3 at;
                Point3 dir;
                Point3 vel = randomPoint(this) * 5.0f;
                Point3 axis(1.0f, 0.0f, 0.0f);
                Point3 centre;
                float spin;
                modelGetShadowPos((_modelHeader *)resources[1].anim, &anim, pos, heading, modelGetNmShadowPoints((_modelHeader *)resources[1].anim) - 1, &centre, &spin, 0, 1.0f);
                burstFrame++;
                matIdent(&m);
                matRot(&m, 2, burstFrame * 2000);
                for (int a = 0; a <= 0xFFFF; a += 1000) {
                    matRot(&m, 2, 1000);
                    matTransform(&dir, &m, &axis);
                    vel.x = (int)(eRand() & 7) - 3;
                    vel.y = (int)(eRand() & 7) - 3;
                    vel.z = (int)(eRand() & 7) - 3;
                    for (int i = 0; i < 80; i++) {
                        float r = randf(this) * (randf(this) * 650.0f + 50.0f) + 24.0f;
                        at = centre + dir * r;
                        P_AddParticle(&saveParticle, &at, &vel, randf(this));
                    }
                }
                if (burstFrame > 3) {
                    burstFrame = 0;
                    saving = 0;
                }
            }
        }
    }
    if (litFrames) {
        if (++litFrames == 0)
            litFrames = 1;
        if (anim.status & 0x80) {
            anim.count = 0;
            animAdd(&anim, (AnimationHeader *)lumpFindResource("savepnt.lmp", "float.anm"), 3);
        }
        lightSetRadius(&light, isin(litFrames << 9) * 4.0f + 120.0f);
        animAdvanceAnimation(&anim, &pos, 0, 0);
    } else if (saved) {
        Point3 at = pos + randomPoint(this) * 10.0f + Point3(0.0f, 0.0f, 50.0f);
        Point3 vel = randomPoint(this) * 10.0f;
        P_AddParticle(&saveParticle2, &at, &vel, 0.0f);
    }
    if (!(frameNm & 7)) {
        updatePlayersReady();
        int dead = -1;
        if (nmNear && nmPlayersAlive != nmPlayers && nmPlayers > 1) {
            for (int i = 0; i < nmPlayers; i++)
                if (netPlayerIsConnected(i) && player[i].hp <= 0.0f)
                    dead = i;
            if (dead != -1 && !gameDeathTimerSingle[dead]) {
                gameDeathTimerSingle[dead] = 240;
                playerRaisePlayer(dead, pos);
                netForceLocalUpdate = 1;
                enumerateAlivePlayers();
                if (netPlayerIsLocal(dead))
                    gameCam->Reset(0, 0);
                gameCam->Update();
                if (netNetworkMode && netPlayerIsLocal(dead))
                    coreStartSwitchScene(4);
            }
        }
        if (!gameCheckNoSaveZone() && playersLeft) {
            if (nmReady > 0) {
                playersLeft = 0;
                saved = 1;
                MC_SaveCheckPoint(0, 0, 0);
            } else if (nmReady == -1 && localNear) {
                unsigned short *text = textGetString("CheckPointNeedPlayers");
                hudSetInfoMessage(text, 120, netGetLocalPlayerNm(0), 0);
            }
        }
    }
}
