// Unit main/Critter.
#include "monsters.h"
#include "net.h"

__listNode *listOnewayLink(ListHead *a, ListHead *b, void *obj);
void modelSetFade(char fade);
void modelResetOptionalParams(void);

// Draws the critter lifted by `lift`; while it dies (states 14 and 16) it is faded out by half of that lift and not drawn at all
// once the fade is 0x62 or more.
void Critter::msg_draw()
{
    Point3 saved = pos;
    pos.z += lift;
    if (state == 14 || state == 16) {
        int fade = (int)(lift * 0.5f);
        modelSetFade(fade);
        if (fade < 0x62)
            draw(model, texture, 0);
        modelResetOptionalParams();
    } else
        draw(model, texture, 0);
    pos = saved;
}

// Touching a critter: one that is dying (state 12) ignores it, one that is frightened (13) calms down into state 14, and an idle
// one (state 0 or 1) with anim428 (at 0x428) set remembers what touched it as an enemy and goes to state 7.
void Critter::msg_collision(GameObject *other)
{
    if (state == 12)
        return;
    if (state == 13) {
        setState(14);
        return;
    }
    if ((unsigned short)state < 2) {
        if (!anim428)
            return;
        if (other)
            listOnewayLink(&enemies, LINKS(other), other);
        setState(7);
    }
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);

// The critter's states: 0 and 1 idle / wander (both pick when to move next), 7 flee, 12 idle animation, 13 and 15 the
// attack animation (15 also resets the lift), 14 and 16 the dying ones. A critter with a "path" tag always goes to 12 first;
// states 13-16 can only move among themselves (13 -> 14, 15 -> 16). Any other state keeps the current one.
void Critter::setState(int newState)
{
    if (newState != 12 && findTagString("path", 0))
        newState = 12;
    if (state == 13 && (unsigned)(newState - 13) >= 2)
        newState = 13;
    else if (state == 14)
        newState = 14;
    if (state == 15 && (unsigned)(newState - 15) >= 2)
        newState = 15;
    else if (state == 16 && (unsigned)(newState - 15) >= 2)
        newState = 16;
    switch (newState) {
    case 12:
        animAddTransitionTo(&animation, anim420, 0.01f, 0x803);
        break;
    case 0:
        f100 = stunStart + f400 + eRand() % 0x78;
        f408 = stunStart + f404 + eRand() % 0x3C;
        animAddTransitionTo(&animation, anim414, 0.3f, 3);
        break;
    case 1:
        f100 = stunStart + f3FC + eRand() % 0x78;
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        if ((flags64 & 0xC00000) && anim424)
            animAddTransitionTo(&animation, anim424, 0.1f, 0x803);
        else
            animAddTransitionTo(&animation, anim420, 0.1f, 0x803);
        break;
    case 7:
        if (!anim428)
            newState = state;
        else {
            f100 = stunStart + eRand() % 0x78 + 0x3C;
            resetRouting();
            animAddTransitionTo(&animation, anim428, 0.01f, 0x803);
        }
        break;
    case 15:
        if (f434 & 1)
            lift = 0.0f;
    case 13:
        f100 = stunStart + 0x12C;
        f408 = stunStart + f404 + eRand() % 0x3C;
        animAddTransitionTo(&animation, anim42C, 0.3f, 3);
        break;
    case 14:
    case 16:
        f100 = stunStart;
        flags |= 1;
        animAddTransitionTo(&animation, anim430, 0.01f, 0x803);
        break;
    default:
        newState = state;
        break;
    }
    state = newState;
}

extern "C" int strcasecmp(const char *a, const char *b);
int strticmp(const char *a, const char *b);
extern char levelName[];

// What sets one kind of critter apart from the others, by the name of its model: how long it idles or wanders, which extra
// animations it has (looked up by name in the lump `lump`), its size, and for some how it sits above the ground or whether
// it starts in a dying (oneshot) state.
void Critter::specificInit(char *name, char *lump)
{
    if (!strcasecmp(name, "bat")) {
        flags |= 1;
        flags64 |= 0x100000;
    } else if (!strticmp(name, "kitten")) {
        f3FC = 0xB4;
        f400 = 0xB4;
        f434 &= ~2;
        f404 = 0x78;
        char *tag = findTagString("name", 0);
        if (tag) {
            for (int i = 0; i < 4; i++) {
                char buf[16];
                sprintf(buf, "kitten%d", i);
                if (!strticmp(tag, buf)) {
                    chunkSet |= 1 << i;
                    break;
                }
            }
        }
        anim418 = (AnimationHeader *)lumpFindResource(lump, "jump_xy.anm");
    } else if (!strcasecmp(name, "pengo")) {
        f3FC = 0x1E0;
        f400 = 0x168;
        f404 = 0x78;
        anim418 = (AnimationHeader *)lumpFindResource(lump, "pengo_cluck.anm");
        anim41C = (AnimationHeader *)lumpFindResource(lump, "pengo_flap.anm");
    } else if (!strcasecmp(name, "shark")) {
        c28 = 0x28;
    } else if (!strcasecmp(name, "crab")) {
        f3FC = 0xB4;
        f400 = 0xB4;
        flags |= 1;
        speedScale = (int)eRand() * 0.0000152587890625f + 1.5f;
    } else if (!strcasecmp(name, "raven")) {
        flags64 |= 0x100000;
        f434 |= 1;
        f43C = 0xC8;
        f404 = 0xF0;
        anim418 = (AnimationHeader *)lumpFindResource(lump, "hop.anm");
        anim41C = (AnimationHeader *)lumpFindResource(lump, "flutter.anm");
        if (!strticmp(levelName + 0x51, "kelsel") || !strticmp(levelName + 0x51, "intro"))
            flags64 |= 0x2000000;
    } else if (!strticmp(name, "fish")) {
        flags |= 1;
        lift += (int)eRand() * 0.0000152587890625f * 60.0f;
    } else if (!strcasecmp(name, "seagull")) {
        flags64 |= 0x100000;
        if (findTagInt("oneshot", 0))
            setState(14);
        else
            setState(15);
        flags |= 1;
        f43C = 0xC8;
        f434 |= 1;
        f404 = 0x168;
        anim418 = (AnimationHeader *)lumpFindResource(lump, "stretch.anm");
        anim41C = (AnimationHeader *)lumpFindResource(lump, "preen.anm");
    } else if (!strcasecmp(name, "rat")) {
        speedScale = 1.2f;
        flags |= 1;
    } else if (!strcasecmp(name, "bullfrog")) {
        f3FC = 0x168;
        f400 = 0x168;
        speedScale = 0.75f;
        flags |= 1;
    } else if (!strcasecmp(name, "catfish")) {
        f434 |= 4;
        flags |= 1;
        turnSpeed = 0.2f;
    } else if (!strcasecmp(name, "fishdead")) {
        f434 |= 4;
        turnSpeed = 0.2f;
        lift = 8.0f;
    } else if (!strcasecmp(name, "drake")) {
        if (findTagString("path", 0))
            return;
        flags64 |= 0x100000;
        setState(15);
        flags |= 1;
        f434 |= 1;
        f43C = 0xC8;
        f404 = 0x168;
        anim418 = (AnimationHeader *)lumpFindResource(lump, "idlea.anm");
        anim41C = (AnimationHeader *)lumpFindResource(lump, "idleb.anm");
    } else if (!strcasecmp(name, "bflya") || !strcasecmp(name, "bflyb")) {
        flags |= 1;
    } else if (!strcasecmp(name, "orca")) {
        c28 = 0x78;
    }
}

extern "C" char *strcpy(char *dst, const char *src);
void objectAddToRunList(GameObject *o);
void objectAddToSlowRunList(GameObject *o);
void animRandomizeTime(AnimationState *a);

// Draft, same size (0x798), 484/486 aligned: only the scheduling of `li t0,18` (fAC) against the frameNm load / the cvt store of
// f43C differs (retail loads frameNm first); statement order tried. D_00480D28 is retail's .sdata 1.2f.
// A critter of the model `name` (lower-cased in place): hit points 4..17, its lump (default "<name>.lmp"), model, texture and
// animations (idle, move, follow, flee and the oneshot idle / flee, each "<name>_<what>.anm" unless a tag names it) are looked up
// by tag; the oneshot ones default to the normal ones. It starts in the state its tags and animations allow, the "changeN" tags
// choose its model chunks, and specificInit sets what depends on the kind.
Critter::Critter(char *name, Point3 pos, short heading, char **tags) : Creature(pos, heading, 0, (float)(int)(eRand() % 14 + 4), tags)
{
    c28 = 10;
    turnSpeed = 1.2f;
    radius = 10.0f;
    createdFrame = frameNm;
    flags |= 8;
    species = 0x12;
    f434 = 2;
    chunkSet = 0;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    f43C = (int)homeRadius;
    lift = 0.0f;
    setParameters(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1);
    f3FC = 0xB4;
    f400 = 0x3C;
    f404 = 0xB4;
    f408 = 0;
    model = 0;
    texture = 0;
    anim430 = 0;
    anim42C = 0;
    anim428 = 0;
    anim424 = 0;
    anim420 = 0;
    anim41C = 0;
    anim418 = 0;
    anim414 = 0;
    for (char *p = name; *p; p++) {
        int c = *p;
        int lower = c;
        if ((_ctype_ + 1)[c] & 1)
            lower = c + 0x20;
        *p = lower;
    }
    char base[16];
    strcpy(base, name);
    char lump[16];
    char file[0x40];
    if (findTagString("lumpname", 0))
        sprintf(lump, "%s.lmp", findTagString("lumpname", 0));
    else
        sprintf(lump, "%s.lmp", base);
    if (findTagString("wakname", 0))
        sprintf(file, "%s.vif", findTagString("wakname", 0));
    else
        sprintf(file, "%s.vif", base);
    model = (_modelHeader *)lumpFindResource(lump, file);
    if (findTagString("rawname", 0))
        sprintf(file, "%s.tex", findTagString("rawname", 0));
    else
        sprintf(file, "%s.tex", base);
    texture = (_texture *)lumpFindResource(lump, file);
    if (findTagString("idlename", 0))
        sprintf(file, "%s.anm", findTagString("idlename", 0));
    else
        sprintf(file, "%s_idle.anm", base);
    anim414 = (AnimationHeader *)lumpFindResource(lump, file);
    if (findTagString("movename", 0))
        sprintf(file, "%s.anm", findTagString("movename", 0));
    else
        sprintf(file, "%s_move.anm", base);
    anim420 = (AnimationHeader *)lumpFindResource(lump, file);
    if (findTagString("followname", 0))
        sprintf(file, "%s.anm", findTagString("followname", 0));
    else
        sprintf(file, "%s_follow.anm", base);
    anim424 = (AnimationHeader *)lumpFindResource(lump, file);
    if (findTagString("fleename", 0))
        sprintf(file, "%s.anm", findTagString("fleename", 0));
    else
        sprintf(file, "%s_flee.anm", base);
    anim428 = (AnimationHeader *)lumpFindResource(lump, file);
    if (findTagString("osidlename", 0))
        sprintf(file, "%s.anm", findTagString("osidlename", 0));
    else
        sprintf(file, "%s_osidle.anm", base);
    anim42C = (AnimationHeader *)lumpFindResource(lump, file);
    if (!anim42C)
        anim42C = anim414;
    if (findTagString("osfleename", 0))
        sprintf(file, "%s.anm", findTagString("osfleename", 0));
    else
        sprintf(file, "%s_osflee.anm", base);
    anim430 = (AnimationHeader *)lumpFindResource(lump, file);
    if (!anim430)
        anim430 = anim428;
    char *turn = findTagString("turnSpeed", 0);
    if (turn)
        sscanf(turn, "%f", &f3F8);
    else
        f3F8 = 1.0f;
    animInitState(&animation);
    gameLineInitPathState(&path, findTagString("path", 0), &this->pos);
    if (path.path) {
        flags |= 5;
        animAdd(&animation, anim420, 0x801);
        animRandomizeTime(&animation);
        setState(12);
    } else if (findTagInt("oneshot", 0))
        setState(13);
    else if (anim414)
        setState(0);
    else if (anim420)
        setState(1);
    for (int i = 0; i < 32; i++) {
        char change[16];
        sprintf(change, "change%d", i);
        if (findTagString(change, 0))
            chunkSet |= 1 << i;
    }
    specificInit(base, lump);
    activeChunks = modelGetActiveChunks(model, chunkSet);
    if (state == 12)
        objectAddToRunList(this);
    else
        objectAddToSlowRunList(this);
    finishConstruction();
}

void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void objectAddToDeleteList(GameObject *o);
short lerpShortRot(short a, short b, float t, float f1, float f2);

static inline float distSquared(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

static inline double absDouble(double x)
{
    return x < 0 ? -x : x;
}

// One frame of a critter. State 12 moves it along its path (and climbs with the path's slope), 0 and 1 idle and wander, 7
// flees, 13 and 15 play the attack animation until a player comes within f43C, 14 and 16 are the dying ones.
void Critter::msg_run()
{
    int moved = 0;
    if (state == 12) {
        active = 1;
        moved = gameLineUpdatePosition(&path);
        if (moved) {
            if (path.placed)
                heading = path.yaw;
            else
                heading = lerpShortRot(heading, path.yaw, f3F8 * 0.25f, 100.0f, -1.0f);
        }
    } else {
        if (everyFrame(model))
            return;
        if (!objectActivationCheck(600))
            return;
    }
    creatureAdvanceAnimation(1.0f);
    switch (state) {
    case 12:
        if (moved) {
            Point2 step;
            step.x = vel.x * 60.0f;
            step.y = vel.y * 60.0f;
            pos.x += step.x * (1.0f / 60.0f);
            pos.y += step.y * (1.0f / 60.0f);
            pos.z = pos.z + (double)path.dir.z * absDouble(sqrtf(step.y * step.y + step.x * step.x)) * (1.0 / 60.0);
            objectUpdateInGrid(this);
            f3C = pos.z;
        }
        break;
    case 0: {
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (anim418 && f408 < stunStart) {
            AnimationHeader *a = anim418;
            if (anim41C && (unsigned short)(eRand() % 2) == 0)
                a = anim41C;
            animAddOneShot(&animation, a, 0.1f, 0.1f, 0x808);
            f408 = stunStart + f404 + eRand() % 0x3C;
        } else if (!(animation.status & 8) && anim420) {
            if (f100 < stunStart || bFarFromHome())
                setState(1);
        }
        break;
    }
    case 1: {
        bool arrived = f434 & 2 ? steerToPosition(wanderTarget) : steerAndRouteToPosition(wanderTarget);
        if (arrived || f100 < stunStart) {
            if (anim414)
                setState(0);
            else {
                resetRouting();
                wanderTarget = Point3(getSmartRandomDestination(200));
                f100 = stunStart + eRand() % 0x78 + 0xB4;
            }
        }
        if (f434 & 4) {
            bool above = worldFindHeight(world, home, radius) + 11.0f < pos.z;
            if (above)
                wanderTarget = home;
        }
        break;
    }
    case 7:
        if (enemies.first) {
            flee2(firstEnemy());
            if (f100 < stunStart) {
                listDestroy(&enemies);
                enemies.first = 0;
                if (anim414)
                    setState(0);
                else
                    setState(1);
            }
        } else if (anim414)
            setState(0);
        else
            setState(1);
        break;
    case 10:
        objectRemoveFromRunList(this);
        death();
        break;
    case 13:
        if (((frameNm ^ frameSlot) & 0xF) == 0) {
            for (int i = 0; i < nmPlayers; i++) {
                Creature *c = player[i].creature;
                if (c) {
                    if (distSquared(pos, c->pos) < f43C * f43C) {
                        setState(14);
                        break;
                    }
                }
            }
        }
        if (anim418 && f408 < stunStart) {
            AnimationHeader *a = anim418;
            if (anim41C && (unsigned short)(eRand() % 2) == 0)
                a = anim41C;
            animAddOneShot(&animation, a, 0.1f, 0.1f, 8);
            f408 = stunStart + f404 + eRand() % 0x3C;
        } else if (!active) {
            if (f100 < stunStart)
                setState(14);
        }
        break;
    case 14:
        if (!active)
            objectAddToDeleteList(this);
        else {
            if (f434 & 1)
                lift += 120.0f * (1.0f / 60.0f);
            f3C = pos.z + lift;
            pos.x += vel.x;
            pos.y += vel.y;
            objectUpdateInGrid(this);
        }
        break;
    case 15:
        if (!active && (flags & 2))
            flags &= ~2;
        else if (!(flags & 2)) {
            if (((frameNm ^ frameSlot) & 0xF) == 0) {
                for (int i = 0; i < nmPlayers; i++) {
                    Creature *c = player[i].creature;
                    if (c) {
                        if (distSquared(pos, c->pos) < f43C * f43C) {
                            setState(16);
                            break;
                        }
                    }
                }
            }
        }
        if (anim418 && f408 < stunStart) {
            AnimationHeader *a = anim418;
            if (anim41C && (unsigned short)(eRand() % 2) == 0)
                a = anim41C;
            animAddOneShot(&animation, a, 0.1f, 0.1f, 8);
            f408 = stunStart + f404 + eRand() % 0x3C;
        }
        break;
    case 16:
        if (!active) {
            flags |= 2;
            pos = home;
            objectUpdateInGrid(this);
            setState(15);
        } else {
            if (f434 & 1)
                lift += 120.0f * (1.0f / 60.0f);
            f3C = pos.z + lift;
            pos.x += vel.x;
            pos.y += vel.y;
            objectUpdateInGrid(this);
        }
        break;
    }
}
