// main/Player's playerMove, in a file of its own: it names parts of the class that player.cpp does not use.
#include "net.h"
#include "item.h"
#include "player.h"
#include "pad.h"
#include "gameobject.h"
#include "vec.h"
#include "attributeset.h"

extern "C" char *strstr(const char *s, const char *sub);
extern "C" int strcmp(const char *a, const char *b);
extern "C" int sprintf(char *dst, const char *fmt, ...);
extern int nmPlayersAlive;
extern Point3 gameFlatCollideNormals[];
int DLG_Active(void);
int netGetCameraCustomControl(int player);

extern struct _worldHeader *world;
extern "C" int abs(int);
extern int shipOn;
int worldPerturbWater(struct _worldHeader *w, Point3 at, float radius, float strength);
int worldCheckForWater(struct _worldHeader *w, Point3 pos, float radius, float *height);
void fxWaterSplash(Point3 at, float scale);
short lerpShortRot(short a, short b, float t, float f1, float f2);
short netGetCameraYaw(int player);
float gameDifficultyScale();
Point3 playerV;                 // the velocity of the last move, in units a second

inline float dotProduct(const Point3 &a, const Point3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// Exact, but held back: in the branches of the styles 2, 1 and 3 the second swing (attackMode == 2) sets `lunge` to the 0.0f it already has. Retail
// loads that 0.0f at the start of each of the three branches into $f20 (0x1a40dc, 0x1a413c, 0x1a41e4) and stores the register, while the other four
// branches store zero directly; the compiler does that only when the value is set twice.
// FAKEMATCH: the two last branches after playerAdvanceAnimation(rate) are identical in retail: it compares the speed with 0.3 through dpcmp
// (0x1a3de0) and never looks at the result.
// Moves the player for one frame. `mode` is what he is doing: 0 walks by the stick (and mixes the walking animations by the speed),
// 1, 4 and 6 stand but may still turn, 2 is the charge straight ahead, 3 stands and does not turn, 5 moves by `to`. Then the
// water at the feet (drowning damage, waves, the splash), the lunge that goes with an attack, the frustum the players share, and
// the move itself. Returns what the walking animation reported.
int Player::playerMove(int mode, struct pad *p, Point3 *to)
{
    Point3 old = pos;
    int planeMask = 0;
    Point3 vel(0.0f, 0.0f, 0.0f);
    int result = 0;
    if (evadeTime) {
        evadeTime--;
        p->leftX = 0.0f;
        p->leftY = 0.0f;
    }
    if (DLG_Active()) {
        p->leftY = 0.0f;
        p->leftX = 0.0f;
    }
    float side = 0.0f;
    float ahead = 0.0f;
    float speed = sqrtf(p->leftX * p->leftX + p->leftY * p->leftY) * 0.814f;
    short dir = iatan2(p->leftX, p->leftY) - netGetCameraYaw(slot) - 16834;
    if (speed > 0.814f)
        speed = 0.814f;
    if (mode != 5 && speed > 0.01f) {
        if (mode == 1) {
            if (action == PLAYER_BLOCKING) {
                float turn = abs(dir - heading) * (1.0f / 5500.0f);
                if (turn > 1.0f)
                    turn = 1.0f;
                animation.slots[5].position += turn * 0.99999995f;
            }
            heading = lerpShortRot(heading, dir, 0.2f, -1.0f, -1.0f);
        } else if (mode != 3) {
            if (mode == 4) {
                heading = lerpShortRot(heading, dir, 0.05136766f, -1.0f, -1.0f);
            } else if (mode == 6) {
                heading = lerpShortRot(heading, dir, speed * 0.08f, -1.0f, -1.0f);
            } else if (shipOn) {
                heading = lerpShortRot(heading, dir, speed * 0.035f, -1.0f, -1.0f);
            } else {
                SpellCharge *charge = (SpellCharge *)checkIfSpellIsRunning(typeid(SpellCharge));
                float scale;
                if (mode == 2 && charge)
                    scale = charge->getYawScale();
                else
                    scale = 0.4f;
                heading = lerpShortRot(heading, dir, scale, -1.0f, -1.0f);
            }
        }
        side = isin(heading + netGetCameraYaw(slot) + 0x4000) * speed;
        ahead = icos(heading + netGetCameraYaw(slot) + 0x4000) * speed;
    }
    if (mode == 2 || action == PLAYER_ATTACKING)
        speed = 1.0f;
    if (quiet) {
        int wet = 1;
        if ((levelFlags & 0x1000) && !(frameNm & 15)) {
            item::description d;
            int hurt = (int)(gameDifficultyScale() * 10.0f);
            giveAttribute(&d, 0x15, hurt, hurt, 0);
            gameAttackResolver(this, 0, (float)hurt, (float)hurt, 100000000, 0, 0, 0x30, &d, 0);
        }
        if (speed < 0.01f) {
            if (!(frameNm & 15))
                wet = worldPerturbWater(world, pos - Point3(0.0f, 0.0f, 12.0f), 300.0f, 12.0f);
        } else {
            wet = worldPerturbWater(world, pos - Point3(0.0f, 0.0f, 12.0f), 300.0f, 12.0f);
        }
        if (!wet)
            quiet = 0;
    } else if (!(frameNm & 3)) {
        float surface;
        if (worldCheckForWater(world, pos, 12.0f, &surface)) {
            quiet = 1;
            char name[64];
            sprintf(name, "foly_wtrsplash_sml%d.anm", syncRand() % 1 + 1);
            if (f471) {
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
                worldPerturbWater(world, pos - Point3(0.0f, 0.0f, 12.0f), 3000.0f, 24.0f);
                Point3 at(pos.x, pos.y, surface);
                fxWaterSplash(at, 1.0f);
            } else {
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 0.4f);
                worldPerturbWater(world, pos - Point3(0.0f, 0.0f, 12.0f), 1000.0f, 24.0f);
            }
        }
    }
    if (mode == 0) {
        float rate;
        if (speed < 0.43f)
            rate = speed * (1.0f / 0.43f);
        else if (speed < 0.7f)
            rate = (speed - 0.43f) * (1.0f / (0.7f - 0.43f)) * (1.35f - 1.0f) + 1.0f;
        else
            rate = (speed - 0.7f) * (1.0f / (1.0f - 0.7f)) * (1.5f - 1.35f) + 1.35f;
        if (rate > 0.01f) {
            walkBlend += 0.1f;
            if (walkBlend > 1.0f) {
                walkBlend = 1.0f;
                animation.slots[0].position = 0.0f;
            }
        } else {
            walkBlend -= 0.1f;
            if (walkBlend < 0.0f)
                walkBlend = 0.0f;
        }
        if (rate < 0.01f && walkBlend < 0.05f) {
            playerAdvanceAnimation(1.0f);
        } else {
            result = (char)playerAdvanceAnimation(rate);
            if (speed >= 0.6f)
                result &= 4;
            else if (speed < 0.6f && speed > 0.3)
                result &= 1;
            else
                result &= 1;
        }
        if (walkSpeed - speed < -0.05f)
            speed = walkSpeed + 0.05f;
        animation.slots[1].weightIn = animation.slots[1].weightOut = walkBlend;
        animation.slots[2].weightIn = animation.slots[2].weightOut = walkBlend * (speed - (0.3 + 0.15)) * 3.0;
        animation.slots[3].weightIn = animation.slots[3].weightOut = walkBlend * (speed - 0.7) * 3.0;
        walkSpeed = speed;
        int yaw = -netGetCameraYaw(slot);
        Point3 push;
        Point3 back(-icos(yaw - 0x4000), -isin(yaw - 0x4000), 0.0f);
        Point3 right(-icos(yaw - 0x8000), -isin(yaw - 0x8000), 0.0f);
        scaleTo(&vel, &back, ahead * -180.0f);
        scaleTo(&push, &right, side * 180.0f);
        vel += push;
        if (tookOff && f471)
            vel *= 1.25f;
        walkVel.x = vel.x;
        walkVel.y = vel.y;
    } else if (mode == 1 || mode == 6 || mode == 4) {
        vel.x = 0.0f;
        vel.y = 0.0f;
        walkBlend = 0.0f;
        animation.slots[1].weightIn = animation.slots[1].weightOut = 0.0f;
        animation.slots[2].weightIn = animation.slots[2].weightOut = 0.0f;
        animation.slots[3].weightIn = animation.slots[3].weightOut = 0.0f;
    } else if (mode == 2) {
        vel.x = icos(heading) * 300.0f;
        vel.y = isin(heading) * 300.0f;
    } else if (mode == 5) {
        vel = *to;
    }
    if (attackMode != 2)
        lastHit = 0;
    if (action == PLAYER_ATTACKING) {
        if (player[slot].animSet == 2) {
            float start = 0.15f;
            float lunge = 0.0f;
            if (attackMode == 2) {
                start = 0.1f;
                lunge = 0.0f;
            }
            float t = frameNm - actionFrame;
            if (t >= start * 60.0f && t <= 22.5f) {
                vel.x = icos(heading) * lunge;
                vel.y = isin(heading) * lunge;
            }
        } else if (player[slot].animSet == 1) {
            float lunge = 0.0f;
            if (attackMode == 2)
                lunge = 0.0f;
            float t = frameNm - actionFrame;
            if (t >= 0.667f * 60.0f && t <= 90.0f) {
                vel.x = icos(heading) * lunge;
                vel.y = isin(heading) * lunge;
            }
        } else if (player[slot].animSet == 0) {
            if (attackMode == 2) {
                float lunge = 0.0f;
                float t = frameNm - actionFrame;
                if (t >= 0.15f * 60.0f && t <= 0.561f * 60.0f) {
                    vel.x = icos(heading) * lunge;
                    vel.y = isin(heading) * lunge;
                }
            } else {
                float lunge = 0.0f;
                float t = frameNm - actionFrame;
                if (t >= 0.15f * 60.0f && t <= 22.5f) {
                    vel.x = icos(heading) * lunge;
                    vel.y = isin(heading) * lunge;
                }
            }
        } else if (player[slot].animSet == 3) {
            float start = 0.433f;
            float lunge = 0.0f;
            if (attackMode == 2) {
                start = 0.1f;
                lunge = 0.0f;
            }
            float t = frameNm - actionFrame;
            if (t >= start * 60.0f && t <= 1.633f * 60.0f) {
                vel.x = icos(heading) * lunge;
                vel.y = isin(heading) * lunge;
            }
        } else if (attackMode == 2) {
            float lunge = 0.0f;
            float t = frameNm - actionFrame;
            if (t >= 0.184f * 60.0f && t <= 0.637f * 60.0f) {
                vel.x = icos(heading) * lunge;
                vel.y = isin(heading) * lunge;
            }
        } else {
            float lunge = 0.0f;
            float t = frameNm - actionFrame;
            if (t >= 0.103f * 60.0f && t <= 0.391f * 60.0f) {
                vel.x = icos(heading) * lunge;
                vel.y = isin(heading) * lunge;
            }
        }
        if (attackMode == 2 && (lastHit & 3)) {
            vel.x = 0.0f;
            vel.y = 0.0f;
        }
    }
    if ((unsigned char)(slowPct - 1) < 60)
        vel *= (60 - slowPct) * 0.016666666f;
    if (nmPlayersAlive > 1 && !netNetworkMode)
        clipVelocityToFrustum(&vel, &planeMask);
    Point3 next;
    next.x = pos.x + vel.x * 0.016666666f;
    next.y = pos.y + vel.y * 0.016666666f;
    next.z = pos.z;
    playerV = Point3(vel.x + this->vel.x * 60.0f, vel.y + this->vel.y * 60.0f, vel.z);
    int hit = move(playerV);
    this->vel = Point2(0.0f, 0.0f);
    if (hit & 3)
        lastHit = hit;
    int wall = hit & 3;
    if (wall) {
        vel2.x = vel2.y = 0.0f;
    } else {
        vel2 = walkVel;
        if ((unsigned char)(slowPct - 1) < 60) {
            vel2.x *= (60 - slowPct) * 0.016666666f;
            vel2.y *= (60 - slowPct) * 0.016666666f;
        }
    }
    if (hit & 4) {
        groundTime = 15;
        if (inAir) {
            footFallSound();
            animation.slots[animation.count - 1].weightOutStep = -0.0583333299f;
            action = PLAYER_IDLE;
            f471 = 0;
            inAir = 0;
        }
        if (!(flags & 0x20000) && mode == 2 && (hit & 3))
            ((SpellCharge *)checkIfSpellIsRunning(typeid(SpellCharge)))->hitSomething(0);
    } else {
        groundTime--;
        if (groundTime < 0)
            groundTime = 0;
    }
    if (!netGetCameraCustomControl(slot) && nmPlayersAlive > 1 && !netNetworkMode) {
        if (next.x != pos.x || next.y != pos.y) {
            Point3 went;
            went.x = pos.x - old.x;
            went.y = pos.y - old.y;
            went.z = pos.z - old.z;
            for (int i = 0; i < 4; i++) {
                if (((planeMask >> i) & 1) && dotProduct(went, gameFlatCollideNormals[i]) < 0.0f) {
                    pos.x = old.x;
                    pos.y = old.y;
                    break;
                }
            }
        }
    }
    return result;
}
