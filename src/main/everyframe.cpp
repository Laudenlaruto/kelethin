// Creature::everyFrame (main/Creature), on its own.
#include "net.h"
#include "gameobject.h"
#include "creature.h"
#include "attribute.h"
#include "line.h"
#include "linepath.h"
#include "objectlists.h"
#include "vec.h"

// Exact (1024 of 1024) with the min.s helper, which each function needs a yes for: 0x0010F484 min.s f0,f0,f3 has the constant 1 first and in its own register, set after 128 and 32 (0x0010F470-0x0010F480); with ?:, if and an inline function 1015 of 1024. Also special: both ways of the slowness test count stunStart up, but retail works out both divisions (0x0010F418-0x0010F454, the second result is not used).
char getClosestLivingPlayer(Point3 at, float best);
GameObject *netGetLocalObject(Creature *c);
int netCheckActivation(Point3 at, float reach);
int gameLineGet(char *name);
void initPosition(gameLinePathState *s);
LinePoint *gameLineGetVert(int line, int index);
void fxRunCreatureFire(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float left, float scale, float height,
                       float size);
void fxRunCreatureShock(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float left, float scale, float height,
                        unsigned int color);
extern "C" char *strcpy(char *, const char *);
extern int localPlayersAlive[];
extern int localNmPlayersAlive;
extern char levelName[];
extern char bossMeterName[];
extern int bossMeterMax;
extern int bossMeterCurrent;

inline float farSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

inline float flatFar(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

// The smaller of two, by the EE's own instruction (as in spellharmtouchrun.cpp).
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

// What a creature does in every frame, whatever it is: its glow fades, it follows its path and its master, it is slowed down by cold and burns, and a boss
// shows how much of it is left.
int Creature::everyFrame(_modelHeader *model)
{
    if (!(flags & 0x40))
        runSpells(pos + Point3(0.0f, 0.0f, height * 0.5f));
    for (int i = 0; i < 2; i++) {
        short *colors[2] = {&glow.r2, &glow.r};
        short *c = colors[i];
        for (int k = 0; k < 4; k++) {
            if (c[k] > 0) {
                c[k] -= 2;
                if (c[k] < 0)
                    c[k] = 0;
            }
            if (c[k] < 0) {
                c[k] += 2;
                if (c[k] > 0)
                    c[k] = 0;
            }
        }
    }
    if (flags64 & 0x8000000) {
        homeRadius = 50.0f;
        char *path = findTagString("PathName", 0);
        if (path) {
            gameLinePathState state;
            gameLineInitPathState(&state, path, &pos);
            state.line = gameLineGet(path);
            initPosition(&state);
            LinePoint *p = gameLineGetVert(state.line, state.index + 1);
            if (p) {
                if (flatFar(pos, p->pos) < homeRadius) {
                    p = gameLineGetVert(state.line, state.index + 2);
                    home = p->pos;
                    wanderTarget = home;
                    f50 = stunStart + 600;
                    f54 = (unsigned char)p->index;
                } else {
                    home = p->pos;
                    wanderTarget = home;
                    if (f54 != (unsigned char)p->index) {
                        f50 = stunStart + 600;
                        f54 = (unsigned char)p->index;
                    }
                    if ((unsigned char)p->index == f54 && f50 < stunStart) {
                        pos = home;
                        objectUpdateInGrid(this);
                    }
                }
            }
        }
    }
    if (confuseTimer)
        confuseTimer--;
    if (stateTimer)
        stateTimer--;
    if (stunStart < stunEnd && !(frameNm & 3))
        addEffect(16, Point3(pos.x, pos.y, pos.z + height));
    if (confuseTimer && !(frameNm & 3))
        addEffect(18, Point3(pos.x, pos.y, pos.z + height));
    if (charmTimer) {
        if (charmTimer != -1)
            charmTimer--;
        if (!charmTimer)
            flags64 &= ~0xC00000LL;
        if (flags64 & 0xC00000) {
            if (f55 < 0 || f55 >= nmPlayers || !player[f55].creature || (player[f55].creature->flags & 8)) {
                f55 = getClosestLivingPlayer(pos, 500.0f);
            } else {
                home = player[f55].creature->pos;
                Point3 way(icos(player[f55].creature->heading) * 30.0f, isin(player[f55].creature->heading) * 30.0f, 0.0f);
                if (flags64 & 0x400000) {
                    home += way;
                } else {
                    home -= way;
                }
            }
            if (flags64 & 0x400000)
                homeRadius = 500.0f;
            else
                homeRadius = 100.0f;
            if (!active && strcasecmp(levelName + 0x51, "kelethin")) {
                static float CHECKDIST = 800.0f;
                Point3 eye = home;
                eye.z += 11.0f;
                Point3 way = pos - home;
                int first = iatan2(way.y, way.x);
                for (int i = 0; i < 32; i++) {
                    short dir = first + i * 0x800;
                    way = Point3(icos(dir), isin(dir), 0.0f);
                    float part = worldHitscan(world, eye, way * CHECKDIST, 1.2f, 3);
                    if (part > 0.0f && part < 1.0f) {
                        Point3 there = home + way * CHECKDIST * part;
                        if ((netNetworkMode && !netCheckActivation(there, 400.0f)) || (!netNetworkMode && farSq(there, worldViewCenter) >= 160000.0f)) {
                            pos = there;
                            objectUpdateInGrid(this);
                            wanderTarget = home;
                            resetRouting();
                            break;
                        }
                    }
                }
            }
        }
    }
    if (slowPct != 60) {                // both ways the same, but retail works out both divisions
        if (slowPct > 0 && slowPct < 60 && ((slowPct >= 30 && frameNm % (60 / (60 - slowPct)) != 0) || frameNm % (60 / slowPct) == 0))
            stunStart++;
        else
            stunStart++;
    }
    if (flash.charmTime > 0.0f) {
        int bright = (int)(minF(1.0f, flash.charmTime) * 128.0f);
        glow.r = glow.b = glow.r2 = glow.b2 = bright;
        glow.a = 32;
        flash.charmTime -= 1.0f / 60.0f;
    }
    if (flash.burnTime > 0.0f) {
        if (netGetLocalObject(this) == this && !(flags & 0x4000000))
            fxRunCreatureFire(model, &animation, pos, heading, &fx, flash.burnTime, speedScale, bodyOffset, (unsigned char)c28);
        flash.burnTime -= 1.0f / 60.0f;
        if (!(frameNm & 0x1F)) {
            item::description d;
            setAttribute(&d, 21, 1, 1, 0);
            gameAttackResolver(this, this, 0.0f, 0.0f, 100000, 0, 0, 0x1180C040, &d, false);
        }
    }
    if (flash.shockTime > 0.0f) {
        if (netGetLocalObject(this) == this && !(flags & 0x4000000))
            fxRunCreatureShock(model, &animation, pos, heading, &fx, flash.shockTime, speedScale, bodyOffset, 0x5E808080);
        flash.shockTime -= 1.0f / 60.0f;
        if (flash.shockTime <= 0.0f) {
            for (int i = 0; i < 3; i++)
                fx.sparks[i].left = 0;
        }
    }
    if (flash.flashRed > 0.0f) {
        flash.flashRed -= 0.06666667f;
        if (flash.flashRed <= 0.0f) {
            flash.flashRed = 0.0f;
            slowPct = 0;
        }
        if (flags & 8)
            slowPct = 0;
        else
            slowPct = flash.flashRed <= 60.0f ? (int)flash.flashRed : 59;
        if (slowPct > 60.0f - resist[1] * 60.0f)
            slowPct = (int)(60.0f - resist[1] * 60.0f);
        if (flags & 0x40) {
            if (slowPct > 30)
                slowPct = 30;
            flash.flashRed -= 0.033333332f;
        } else if (isBoss(this) && slowPct > 15) {
            slowPct = 15;
        } else if (slowPct > 30) {
            slowPct = 30;
        }
    }
    if (timers[7]) {
        if (timers[7] <= 0 || (flags & 8)) {
            timers[7] = 0;
            slowPct = 0;
        } else if (frameNm - glowFrame < 31) {
            slowPct = (frameNm - glowFrame) * 2;
            if (slowPct > 60)
                slowPct = 60;
        } else if (timers[7] < 31) {
            slowPct = timers[7];
        } else {
            slowPct = 60;
        }
        if (slowPct > 60.0f - resist[4] * 60.0f)
            slowPct = (int)(60.0f - resist[4] * 60.0f);
    }
    if (flash.flashBlue > 0.0f) {
        flash.flashBlue -= 1.0f / 60.0f;
        if (!(frameNm & 0x1F)) {
            int more = (int)eRand() % (f372 - f370 + 1);
            gameAttackResolver(this, this, f370 * 0.1f, more * 0.1f, 100000, 0, 0, 0x80C040, 0, false);
        }
    }
    if (flash.flashGlow > 0.0f) {
        flash.flashGlow -= 1.0f / 60.0f;
        if (!(frameNm & 0x1F)) {
            int more = (int)eRand() % (f376 - f374 + 1);
            gameAttackResolver(this, this, f374 * 0.1f, more * 0.1f, 100000, 0, 0, 0x80C040, 0, false);
        }
    }
    if (flags64 & 1) {
        int near = 0;
        if (active) {
            for (int i = 0; i < localNmPlayersAlive; i++) {
                Creature *c = player[localPlayersAlive[i]].creature;
                if (c && farSq(c->pos, pos) < homeRadius * homeRadius) {
                    flags64 |= 0x80000000LL;
                    strcpy(bossMeterName, getMinibossName());
                    bossMeterMax = (int)maxHitPoints;
                    bossMeterCurrent = (int)hitPoints;
                    near = 1;
                    break;
                }
            }
        }
        if (!near && (flags64 & 0x80000000LL)) {
            bossMeterCurrent = 0;
            bossMeterMax = 0;
            flags64 &= ~0x80000000LL;
        }
    }
    if ((levelFlags & 0x100) && slowPct < 20)
        slowPct = 20;
    f40 += (pos.z - f3C) * 3.0f;
    f40 -= sqrtf(0.09f) * f40;
    f3C += f40 * (1.0f / 60.0f);
    return 0;
}
