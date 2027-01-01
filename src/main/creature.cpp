#include "creature.h"
#include "playergold.h"
#include "insphere.h"
#include "monsters.h"


int creature::numInRegion(Point3 p, float r)
{
    GameObject *list[128];
    int n = 0;
    Point3 lo, hi;
    Point3 *plo = &lo, *phi = &hi;
    float lx = p.x - r;
    float ly = p.y - r;
    float lz = p.z - r;
    plo->x = lx;
    plo->y = ly;
    float hx = p.x + r;
    float hy = p.y + r;
    float hz = p.z + r;
    lo.z = lz;
    phi->x = hx;
    phi->y = hy;
    hi.z = hz;
    objectFindInBox(lo, hi, list, 128);
    for (int i = 0; list[i]; i++) {
        if ((list[i]->flags & 0x68) == 0x20)
            n++;
    }
    return n;
}

void Creature::initMiniboss()
{
    miniboss = 1;
}

const char *Creature::getMinibossName()
{
    return "Pablo The Great";
}

void creatureGetParams()
{
}

int Creature::setStateProcessing(int *state)
{
    if (processing) {
        if (*state == 1)
            return 1;
    }
    if (*state == 3 && !bExitStatePersueIdle())
        *state = 5;
    return 0;
}

int Creature::move(Point3 delta)
{
    return genericMove(delta, 0);
}

int Creature::turnToFaceEnemy()
{
    if (enemies.first)
        turnToFace(0, ((GameObject *)enemies.first->object)->pos);
    return 0;
}

void Creature::death()
{
    char *script = findTagString("deathScript", 0);
    char *drop;
    if (script)
        scriptStart(script);
    drop = findTagString("dropitem", 0);
    if (drop)
        item::dropItem(pos, drop);
    if (flags & 2) {
        flags |= 0x4000;
        animSetToEnd(&animation);
        objectAddToDeleteList(this);
    }
}

void Creature::charm(int duration)
{
    if (flags & 0x20) {
        charmTimer = duration;
        listDestroy(&enemies);
        enemies.first = 0;
    }
}

void Creature::stun(int duration)
{
    if (state != 10) {
        this->stunEnd = stunStart + duration;
        setState(9);
    }
}

void Creature::confuse(int duration)
{
    confuseTimer = duration;
    listDestroy(&enemies);
    enemies.first = 0;
}

int Creature::enemyInZone(float radius, short zone)
{
    if (enemies.first)
        return objectInZone(firstEnemy(), radius, zone) != 0;
    return 0;
}

int Creature::bFarFromHome()
{
    Point3 *p = &pos;
    Point3 *h = &home;
    float dx = p->x - h->x;
    float dy = p->y - h->y;
    float dz = p->z - h->z;
    if (homeRadius * homeRadius < dx * dx + dy * dy + dz * dz)
        return 1;
    return 0;
}

void sleepMonster(GameObject *o)
{
    Creature *c = (Creature *)o;
    int f = c->flags;
    if (f & 0x20) {
        if (!(f & 0x40)) {
            if (!c->processing) {
                c->processing = (unsigned char)c->processing | 0x10;
                if (c->state != 10)
                    c->setState(0);
                listDestroy(&c->enemies);
            }
        }
    }
}

void wakeMonster(GameObject *o)
{
    Creature *c = (Creature *)o;
    int f = c->flags;
    if (f & 0x20) {
        if (!(f & 0x40))
            c->processing = (unsigned char)c->processing & 0xEF;
    }
}

void Creature::setAnimEventFlags(int anim, float t0, int f0, float t1, int f1, float t2, int f2, float t3,
                                 int f3)
{
    resources[anim].anim->events[0].time = t0;
    resources[anim].anim->events[0].flags = f0;
    resources[anim].anim->events[1].time = t1;
    resources[anim].anim->events[1].flags = f1;
    resources[anim].anim->events[2].time = t2;
    resources[anim].anim->events[2].flags = f2;
    resources[anim].anim->events[3].time = t3;
    resources[anim].anim->events[3].flags = f3;
}

void Creature::setAnimEventFlagsResMap(resourceMap *map, int anim, float t0, int f0, float t1, int f1,
                                       float t2, int f2, float t3, int f3)
{
    map[anim].anim->events[0].time = t0;
    map[anim].anim->events[0].flags = f0;
    map[anim].anim->events[1].time = t1;
    map[anim].anim->events[1].flags = f1;
    map[anim].anim->events[2].time = t2;
    map[anim].anim->events[2].flags = f2;
    map[anim].anim->events[3].time = t3;
    map[anim].anim->events[3].flags = f3;
}

int Creature::steerAndRouteToEnemy()
{
    if (!enemies.first)
        setState(0);
    else
        return steerAndRouteToPosition(firstEnemy()->pos);
#ifdef FAYDARK_PC
    return 0;                   // the original returns nothing here
#endif
}

int Creature::smartWander()
{
    if (steerAndRouteToPosition(wanderTarget))
        setState(0);
    if (routeCount >= 4) {
        resetRouting();
        wanderTarget = getSmartRandomDestination(300);
        return 0;
    }
    return 1;
}

void Creature::msg_moveCollision(GameObject **others)
{
    while (*others)
        others++;
}

void Creature::msg_trigger(int id)
{
    if (showName) {
        if (findTagString("dialogScript", 0)) {
            if (!DLG_SetMutex())
                scriptStart(findTagString("dialogScript", 0));
        }
    }
}

void Creature::setActiveChunks()
{
    if (getModel())
        activeChunks = modelGetActiveChunks(getModel(), chunkSet);
}

void Creature::plotRoute(Point3 target, float closeRadius, float shootRadius, int mode)
{
    if (mode == 1)
        worldPlotRouteCantShoot(world, pos, target, shootRadius, this, (RouteBuffer *)route, 16);
    else if (shootRadius != 0)
        worldPlotRouteCanShoot(world, pos, target, shootRadius, this, (RouteBuffer *)route, 16);
    else
        worldPlotRouteCloseTo(world, pos, target, closeRadius, this, (RouteBuffer *)route, 16);
    routeIndex = 16;
}

Spell *Creature::checkIfSpellIsRunning(const type_info &t)
{
    ListNode *n;
    for (n = spells.first; n; n = n->next) {
        if (n->object && typeid(*(Spell *)n->object) == t)
            return (Spell *)n->object;
    }
    return 0;
}

void Creature::terminateSpell(const type_info &t)
{
    delete checkIfSpellIsRunning(t);
}

int Creature::pointInZone(Point3 p, float minR, float maxR, short dir, short zone)
{
    Point3 d;
    Point3 t;
    Point3 *pp = &pos;
    Point3 *tp = &t;
    float tx = p.x - pp->x;
    float ty = p.y - pp->y;
    float tz = p.z - pp->z;
    tp->x = tx;
    t.y = ty;
    t.z = tz;
    d = *tp;
    short ang = 0x4000 - iatan2(d.x, d.y);
    int a = (short)(ang - dir);
    a = a < 0 ? -a : a;
    if (a < zone) {
        Point3 *q = &pos;
        float dx = q->x - p.x;
        float dy = q->y - p.y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist < maxR && minR <= dist) {
            Point3 from = *q;
            from.z += height;
            float hit = worldHitscan(world, from, d, 1.1f, 3);
            if (hit < 0 || hit > 1)
                return 1;
        }
    }
    return 0;
}

int Creature::objectInZone(GameObject *o, float r, short zone)
{
    int result = 0;
    if (o) {
        Point3 d;
        d.x = o->pos.x - pos.x;
        d.y = o->pos.y - pos.y;
        d.z = (o->pos.z + o->height * 0.5f) - (pos.z + height * 0.5f);
        short ang = 0x4000 - iatan2(d.x, d.y);
        int a = (short)(ang - heading);
        a = a < 0 ? -a : a;
        if (a < zone) {
            Point3 *p = &pos;
            Point3 *q = &o->pos;
            float dx = p->x - q->x;
            float dy = p->y - q->y;
            if (dx * dx + dy * dy - o->radius < r * r) {
                Point3 from = *p;
                from.z += height;
                float hit = worldHitscan(world, from, d, 1.1f, 3);
                if (hit < 0 || hit > 1)
                    result = 1;
            }
        }
    }
    return result;
}

int isBoss(GameObject *o)
{
    if (!(o->flags & 0x20))
        return 0;
    if ((int)(((Creature *)o)->flags64 & 1))
        return 1;
    if (typeid(*o) == typeid(AntQueen))
        return 1;
    if (typeid(*o) == typeid(Arenabeast))
        return 1;
    if (typeid(*o) == typeid(CloudGiant) && ((CloudGiant *)o)->phase == 1)
        return 1;
    if (typeid(*o) == typeid(Innoruuk))
        return 1;
    if (typeid(*o) == typeid(Minion))
        return 1;
    if (typeid(*o) == typeid(MummyKing))
        return 1;
    if (typeid(*o) == typeid(SpiderQueen))
        return 1;
    if (typeid(*o) == typeid(UndeadKnight))
        return 1;
    return (typeid(*o) == typeid(VampireLord)) != 0;
}

int Creature::objectActivationCheck(int range)
{
    bool old = active;
    char *script;
    wasActive = old;
    if (flags64 & 0x10000000)
        active = objectActiveProcessing(this, old, 0xABE0) != 0;
    else
        active = objectActiveProcessing(this, old, range) != 0;
    if (flags & 0xC00000) {
        if (old != active) {
            if (!active) {
                script = findTagString("followLostScript", 0);
                if (script)
                    scriptStart(script);
            } else {
                script = findTagString("followFoundScript", 0);
                if (script)
                    scriptStart(script);
            }
        }
    }
    if (!active)
        animResetFramestates(&animation);
    return active;
}

void Creature::addSpell(Spell *spell)
{
    if (spell)
        listOnewayLink(&spells, &spell->list04, spell);
}

void creature::sleepMonsters()
{
    objectIterateRunLists(sleepMonster);
}

void creature::wakeMonsters()
{
    objectIterateRunLists(wakeMonster);
}

Point3 Creature::getCurrentRoutePoint()
{
    Point3 p;
    p.x = -1.0f;
    p.y = -1.0f;
    p.z = -1.0f;
    if (routeIndex < 16) {
        p.x = route[routeIndex].x;
        p.y = route[routeIndex].y;
    }
    return p;
}

void Creature::resetRouting()
{
    routeCount = 0;
    routeIndex = 0;
    route[0].y = -1;
    routeTarget.y = -1.0f;
    routeTarget.x = -1.0f;
    route[0].x = -1;
}

void Creature::msg_route(int restart)
{
    routeIndex = 0;
    if (restart) {
        routeCount = 0;
    } else {
        route[0].x = -1;
        route[0].y = -1;
        routeCount = routeCount + 1;
    }
}

void Creature::msg_alert(int kind, float radius, Point3 where, GameObject *who)
{
}

void Creature::msg_collisionWorld(Point3 where)
{
}

void Creature::msg_collision(GameObject *other)
{
}

int Creature::bExitStatePersueIdle()
{
    return stateTimer == 0;
}

extern int nmPlayers;

char getClosestLivingPlayer(Point3 p, float best)
{
    int found = -1;
    for (int i = 0; i < nmPlayers; i++) {
        GameObject *o = player[i].creature;
        if (o && !(o->flags & 8)) {
            Point3 *q = &o->pos;
            float dx = p.x - q->x;
            float dy = p.y - q->y;
            float dz = p.z - q->z;
            float d = sqrtf(dx * dx + dy * dy + dz * dz);
            if (d < best) {
                best = d;
                found = i;
            }
        }
    }
    return found;
}

void Creature::runStandardGlow()
{
    int r = 0, g = 0, b = 0, a = 0;
    switch (glowType) {
    case 1: r = 30; g = 30; b = 30; a = 50; break;
    case 2: r = 30; g = 15; b = 15; a = 50; break;
    case 3: r = 15; g = 15; b = 30; a = 50; break;
    case 4: r = 10; g = 20; b = 10; a = 50; break;
    case 7: r = 20; g = 20; b = 15; a = 50; break;
    case 5: r = 20; g = 20; b = 10; a = 50; break;
    case 6:
    case 8: r = 20; g = 0; b = 30; a = 50; break;
    }
    if (!(glow.r < r)) r = glow.r;
    if (!(glow.g < g)) g = glow.g;
    if (!(glow.b < b)) b = glow.b;
    if (!(glow.a < a)) a = glow.a;
    glow.r = r;
    glow.g = g;
    glow.b = b;
    glow.a = a;
}

GameObject *Creature::ISeeDeadPeople(float r)
{
    Point3 lo, hi;
    GameObject *list[256];
    Point3 *phi = &hi;
    lo.x = pos.x - r;
    lo.y = pos.y - r;
    lo.z = pos.z - r;
    phi->x = pos.x + r;
    hi.y = pos.y + r;
    hi.z = pos.z + r;
    objectFindInBox(lo, hi, list, 256);
    for (int i = 0; list[i]; i++) {
        GameObject *o = list[i];
        if ((o->flags & 0x2A) == 0x28 && (((Creature *)o)->animation.status & 0x80) &&
            typeid(*o) == typeid(*this))
            return list[i];
    }
    return 0;
}

extern int activePlayer;
int gameSomeoneInShop();
int netPlayerIsLocal(int player);
void shopStart(int player, int a, int b);

// Creature::msg_poke is in creaturepoke.cpp: here its code changed with new names in creature.h.
// Creature::msg_getPokeName is in creaturepokename.cpp, for the same reason.

float Creature::pathIsClear(Point3 from, short ang, float dist)
{
    float best = 1.0f;
    Point3 dir;
    dir.x = icos(ang) * dist;
    dir.y = isin(ang) * dist;
    dir.z = 0;
    Point3 p = from;
    p.z += 13.0f;
    float hit = worldHitscanWithObjects(world, p, dir, dist, this, 0, 3, 0);
    if (hit < 0 || hit > 1.0f) {
    } else
        best = hit;
    return best;
}

// pathIsClear, as expanded inside findClearPath.
static inline float probePath(Creature *c, Point3 from, short ang, float dist)
{
    float best = 1.0f;
    Point3 dir;
    dir.x = icos(ang) * dist;
    dir.y = isin(ang) * dist;
    dir.z = 0;
    Point3 p = from;
    p.z += 13.0f;
    float hit = worldHitscanWithObjects(world, p, dir, dist, c, 0, 3, 0);
    if (hit < 0 || hit > 1.0f) {
    } else
        best = hit;
    return best;
}

// The probes are pathIsClear expanded inline (by-value Point3 copy + local copy give retail's three stack frames
// each); the third probe's value goes through `r` as in pathIsClearForRadius.
// The ang that leaves the longest clear run: tries up to 32 headings in steps of 0x800 (direction chosen by `dir`),
// sweeping from the point and from points a body radius to either side.
short Creature::findClearPath(Point3 from, short ang, char dir, float scale)
{
    short bestAng = ang;
    float bestHit = 0.0f;
    Point3 *ps = &from;
    Point3 left = *ps;
    Point3 right = *ps;
    int step = 0x800;
    if (!dir)
        step = -0x800;
    for (int tries = 0; tries < 32; tries++) {
        left.x = ps->x + icos(ang - 0x4000) * radius;
        left.y = ps->y + isin(ang - 0x4000) * radius;
        right.x = ps->x + icos(ang + 0x4000) * radius;
        right.y = ps->y + isin(ang + 0x4000) * radius;
        float a = probePath(this, *ps, ang, scale * radius);
        float m = a;
        if (bestHit < m) {
            float r = probePath(this, left, ang, scale * radius);
            if (r < a)
                m = r;
            if (bestHit < m) {
                float r3 = probePath(this, right, ang, scale * radius);
                r = r3;
                if (r < m)
                    m = r;
                if (bestHit < m) {
                    bestHit = m;
                    bestAng = ang;
                }
            }
        }
        if (bestHit == 1.0f)
            break;
        ang = ang + step;
    }
    return bestAng;
}

int Creature::enemyInZone2(float minR, float maxR, short dir, short zone, float lead, int los)
{
    if (enemies.first) {
        Point3 t = firstEnemy()->pos;
        if (lead != 0) {
            Creature *e = (Creature *)enemies.first->object;
            if (e->flags & 0x20) {
                t.x += e->vel2.x * lead;
                t.y += e->vel2.y * lead;
            }
        }
        Point3 *p = &pos;
        Point3 d;
        Point3 *pd = &d;
        float ex = t.x - p->x;
        float ey = t.y - p->y;
        float ez = t.z - p->z;
        pd->x = ex;
        d.y = ey;
        d.z = ez;
        int a = (short)(iatan2(d.y, d.x) - dir);
        a = a < 0 ? -a : a;
        if (a < zone) {
            float dx = p->x - t.x;
            float dy = p->y - t.y;
            float dist = sqrtf(dx * dx + dy * dy);
            float er = firstEnemy()->radius;
            if (dist < maxR + er && minR - er <= dist) {
                Point3 from = *p;
                from.z += height * 0.5f;
                float hit;
                if (los)
                    hit = worldHitscan(world, from, d, 1.1f, 0);
                else
                    hit = worldHitscan(world, from, d, 1.1f, 3);
                if (hit < 0)
                    return 1;
                return hit > 1.0f;
            }
        }
    }
    return 0;
}

// The box is filled like numInRegion's: x and y through pointers, z last.
void sendAlertMessage(int kind, float radius, Point3 where, GameObject *who)
{
    GameObject *list[128];
    Point3 lo, hi;
    Point3 *plo = &lo, *phi = &hi;
    float lx = where.x - radius;
    float ly = where.y - radius;
    float lz = where.z - radius;
    plo->x = lx;
    plo->y = ly;
    float hx = where.x + radius;
    float hy = where.y + radius;
    float hz = where.z + radius;
    lo.z = lz;
    phi->x = hx;
    phi->y = hy;
    hi.z = hz;
    objectFindInBox(lo, hi, list, 128);
    for (int i = 0; list[i]; i++)
        list[i]->msg_alert(kind, radius, where, who);
}

// Creature::getNextRoutePoint is in nextroutepoint.cpp.

void Creature::runSpells(Point3 p)
{
    for (ListSafeIterator it(&spells, 0); it.back; it.next()) {
        Spell *s = (Spell *)it.back->object;
        s->run(p, heading);
    }
}

void Creature::msg_hurt(float damage, GameObject *from, int kind)
{
    if (processing == 0) {
        lastHurtFrame = frameNm;
        hurtFlags |= kind;
        if (from) {
            if (hitPoints > 0.0f) {
                hurtDir = 0x4000 - iatan2(pos.x - from->pos.x, pos.y - from->pos.y);
                listDestroy(&hurtBy);
                GameObject *o = from;
                if (o->flags & 0x80) {
                    ListNode *n = ((LinkedObject *)o)->link;
                    if (n)
                        o = (GameObject *)n->object;
                }
                if (o)
                    listOnewayLink(&hurtBy, &o->list00, o);
            }
        }
        hitPoints = hitPoints - damage;
        damageTaken = damageTaken + damage;
    }
}

extern unsigned char gameCreatureThinkSpinner;
extern signed char cutMode;
void objectRemoveFromGrid(GameObject *o);

Creature::Creature(Point3 p, short h, resourceMap *res, float hp, char **tags)
    : GameObject(p, res, tags), steer(0.0f, 0.0f, 0.0f), home(p)
{
    heading = h;
    flags |= 0x20;
    damageTaken = 0.0f;
    speedScale = 1.0f;
    bodyOffset = 0.0f;
    hitPoints = hp;
    maxHitPoints = hp;
    activeChunks = -1;
    route[0].x = -1;
    route[0].y = -1;
    routeIndex = 0;
    routeRetryFrame = 0;
    turnVel = 0;
    hurtFlags = 0;
    processing = 0;
    f100 = 0;
    routeCount = 0;
    charmTimer = 0;
    confuseTimer = 0;
    stunStart = 0;
    lastHurtFrame = 0;
    slowPct = 0;
    miniboss = 0;
    f55 = -1;
    glowType = 0;
    f3C = pos.z;
    homeRadius = 1000.0f;
    fD0 = 0;
    fD8 = 0;
    fD4 = 0;
    frameSlot = gameCreatureThinkSpinner++;
    if (!cutMode) {
        char *script = findTagString("initScript", 0);
        if (script)
            scriptStart(script);
    }
    if (findTagInt("wait", 0))
        processing = findTagInt("wait", 0);
    if (findTagInt("hide", 0)) {
        processing = 3;
        objectRemoveFromGrid(this);
    }
    if (findTagString("ShowName", 0)) {
        showName = findTagString("ShowName", 0);
        flags |= 0x100000;
    }
    if (findTagInt("Dead", 0))
        damageTaken = 1000.0f;
    if (findTagInt("HomeRange", 0))
        homeRadius = findTagInt("HomeRange", 0);
    if (findTagInt("Scale", 0))
        speedScale = findTagInt("Scale", 0) * 0.01f;
    if (findTagInt("MiniBoss", 0))
        flags64 |= 1;
    if (findTagString("light1", 0) || findTagString("light2", 0) ||
        findTagString("ambient", 0))
        flags64 |= 0x40000000;
    startHeading = heading;
}

void Creature::finishConstruction()
{
    if (flags64 & 1)
        initMiniboss();
    if (getModel()) {
        int minX, minY, minZ, maxX, maxY, maxZ;
        modelGetBoundingBox(getModel(), -1, &minX, &minY, &minZ, &maxX, &maxY, &maxZ);
        height = maxZ - minZ;
        if (height < 60.0f)
            height = 60.0f;
        c29 = (int)height + 1;
    }
    if (findTagString("dead", 0)) {
        flags64 |= 0x100000000LL;
        setState(10);
        animSetToEndFullyBlended(&animation);
    }
}

// Spells still attached are deleted; the members (spells, fx, hurtBy, enemies, animation) then
// destroy themselves.
Creature::~Creature()
{
    ListSafeIterator it(&spells, 0);
    while (it.back) {
        delete (Spell *)it.back->object;
        it.next();
    }
}

#include "vec.h"

// Its float constants are literals, as in the original (declared as extern D_ floats they compiled differently).
float creatureBossHPScale()
{
    float scale = 1.0f;
    switch (gameDifficulty) {
    case 0:
        scale = 0.7f;
        break;
    case 2:
        scale = 1.3f;
        break;
    case 3:
        scale = 5.0f;
        break;
    }
    if (nmPlayers == 2)
        scale *= 1.7f;
    return scale;
}

void Creature::setParameters(float hpScale, float p1, float p2, float p3, float p4, int rollHp)
{
    if (flags64 & 1) {
        hpScale *= 15.0f;
        p2 *= 1.3f;
        p3 *= 3.0f;
        p4 *= 7.0f;
    }
    if (nmPlayers >= 2) {
        if (netNetworkMode) {
            for (int i = 0; i < nmPlayers; i++)
                netPlayerIsConnected(i);
        }
        float others = nmPlayers - 1;
        p4 *= others + 1.0f;
        hpScale *= others * 0.35f + 1.0f;
    }
    if (rollHp) {
        hitPoints = (float)((int)(eRand() % 6) + 18) * powf(hpScale * worldDifficulty, 0.8f);
        if (gameDifficulty == 2)
            hitPoints = hitPoints * 1.5f;
        else if (gameDifficulty == 3)
            hitPoints = hitPoints + hitPoints;
        maxHitPoints = hitPoints;
    }
    statE = (int)(p1 * 12.0f * worldDifficulty);
    statA = (int)(p2 * powf(worldDifficulty, 1.1f));
    statB = (int)(2.0f * p2 * powf(worldDifficulty, 1.1f));
    if (statB < statA + 1)
        statB = (unsigned short)statA + 1;
    statC = (int)(worldDifficulty * 12.0f * p3);
    statD = powf(p4 * worldDifficulty, 1.322f) * 8.0f;
    if (findTagInt("Dead", 0))
        hitPoints = 0.0f;
}

// What a boss leaves behind: the regular drop, two guaranteed ones, and one per player.
// (a macro: retail passes the one copy of `pos` to every call, an inline function would copy it again)
#define bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, gold1, quality1, gold2, quality2, quality3)       \
    {                                                                                                            \
        item::dropTreasure(pos, angle, p0, p1, p2, p3, p4, p5, kind, 0);                                         \
        item::dropTreasure(pos, angle, p0, p1, gold1, 1.0f, quality1, 1.0f, 0, 0);                               \
        item::dropTreasure(pos, angle, p0, p1, gold2, 1.0f, quality2, 1.0f, 0, 0);                               \
        for (int i = 0; i < nmPlayers; i++)                                                                      \
            item::dropTreasure(pos, angle, p0, p1, 0.0f, 0.0f, quality3, 1.0f, 0, 1);                            \
    }

// Bosses leave a bigger pile (retail has a separate copy of it in every typeid arm); everything else drops
// what the caller asked for, scaled up for minibosses (flags64 bit 0) and glowing ones.
void Creature::dropTreasure(Point3 pos, int angle, float p0, float p1, float p2, float p3, float p4, float p5,
                            char *kind)
{
    if (flags64 & 0x100000000LL)
        return;
    if (typeid(*this) == typeid(SuperOrc))
        bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, 4.0f, 6.0f, 5.0f, 7.0f, 8.0f)
    else if (typeid(*this) == typeid(SpiderQueen))
        bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, 4.0f, 6.0f, 5.0f, 7.0f, 8.0f)
    else if (typeid(*this) == typeid(AntQueen))
        bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, 4.0f, 6.0f, 5.0f, 7.0f, 8.0f)
    else if (typeid(*this) == typeid(UndeadKnight))
        bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, 4.0f, 6.0f, 5.0f, 7.0f, 8.0f)
    else if (typeid(*this) == typeid(VampireLord))
        bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, 4.0f, 6.0f, 5.0f, 7.0f, 8.0f)
    else if (typeid(*this) == typeid(Arenabeast))
        bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, 4.0f, 6.0f, 5.0f, 7.0f, 8.0f)
    else if (typeid(*this) == typeid(SeaMonster) && (int)(flags64 & 1))
        bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, 4.0f, 6.0f, 5.0f, 7.0f, 8.0f)
    else if (typeid(*this) == typeid(CloudGiant) && ((CloudGiant *)this)->phase)
        bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, 4.0f, 6.0f, 5.0f, 7.0f, 8.0f)
    else if (typeid(*this) == typeid(Minion))
        bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, 4.0f, 6.0f, 5.0f, 7.0f, 8.0f)
    else if (typeid(*this) == typeid(MummyKing))
        bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, 4.0f, 6.0f, 5.0f, 7.0f, 8.0f)
    else if (typeid(*this) == typeid(Innoruuk))
        bossTreasure(pos, angle, kind, p0, p1, p2, p3, p4, p5, 15.0f, 7.0f, 20.0f, 8.0f, 9.0f)
    else {
        if ((int)(flags64 & 1)) {
            p2 *= 5.0f;
            p4 *= 7.0f;
        }
        if (glowType) {
            p2 *= 3.0f;
            p4 *= 3.0f;
        }
        item::dropTreasure(pos, angle, p0, p1, p2, p3, p4, p5, kind, 0);
    }
}
#undef bossTreasure

// Its float constants are literals, as in the original (declared as extern D_ floats they compiled differently).
Point3 Creature::getSmartRandomDestination(int range)
{
    float reach = range;
    if (homeRadius < reach)
        reach = (int)homeRadius;
    int span = (int)(reach * 0.707f);
    Point3 *me = &pos;
    Point3 *center = &home;
    float dx = me->x - center->x;
    float dy = me->y - center->y;
    float dz = me->z - center->z;
    float distSq = dx * dx + dy * dy + dz * dz;
    Point3 dest;
    if ((float)(span * span) <= distSq) {
        dest = *center;
    } else if ((flags64 & 0x400000) && distSq > 1e+4f) {
        dest = *center;
    } else {
        for (int tries = 0; tries < 10; tries++) {
            dest.x = home.x + (float)((int)(eRand() & (span * 2)) - span);
            dest.y = home.y + (float)((int)(eRand() & (span * 2)) - span);
            dest.z = home.z;
            float h = worldFindStandHeight(world, dest, radius);
            if (pos.z - 12.0f < h && h < pos.z + 12.0f)
                break;
        }
    }
    return dest;
}

short Creature::creatureFindLeadYaw(GameObject *target, float speed)
{
    if (!target)
        return 0;
    Point3 lead = target->pos;
    if (target->flags & 0x40) {
        Point3 *tp = &target->pos;
        Point3 *mp = &pos;
        float dx = tp->x - mp->x;
        float dy = tp->y - mp->y;
        float scale = sqrtf(dx * dx + dy * dy) / speed;
        lead.x += ((Creature *)target)->vel2.x * scale;
        lead.y += ((Creature *)target)->vel2.y * scale;
    }
    short yaw = 0x4000 - iatan2(lead.x - pos.x, lead.y - pos.y);
    return yaw + (int)(eRand() % 1800) - 900;
}

int Creature::findEnemyLeadPosition(float speed, Point3 *out)
{
    if (!enemies.first)
        return 0;
    Creature *enemy = (Creature *)firstEnemy();
    Point3 *mp = &pos;
    Point3 lead = enemy->pos;
    float dx = lead.x - mp->x;
    float dy = lead.y - mp->y;
    float scale = sqrtf(dx * dx + dy * dy) / speed;
    lead.x += enemy->vel2.x * scale;
    lead.y += enemy->vel2.y * scale;
    lead.z += enemy->height * 0.5f;
    if (out)
        *out = lead;
    return 1;
}

int Creature::produceMeleeDamage(float reach, int minDamage, int maxDamage, int kind, int flagsArg,
                                 item::description *weapon)
{
    int result = 0;
    if (enemies.first) {
        GameObject *enemy = firstEnemy();
        Point3 tip;
        tip.x = pos.x + icos(heading) * reach;
        tip.y = pos.y + isin(heading) * reach;
        tip.z = pos.z;
        Point3 *ep = &firstEnemy()->pos;
        float dx = ep->x - tip.x;
        float dy = ep->y - tip.y;
        float dz = ep->z - tip.z;
        if (sqrtf(dx * dx + dy * dy + dz * dz) < 60.0f && !(firstEnemy()->flags & 8))
            result = gameAttackResolver(enemy, this, (float)minDamage, (float)maxDamage, kind, 0, 0, flagsArg,
                                        weapon, false);
    }
    return result;
}

void Creature::produceGeneralDamage(float minR, float maxR, short dir, short zone, int minDamage, int maxDamage,
                                    int kind, int flagsArg, item::description *weapon)
{
    GameObject *target;
    if (enemies.first && pointInZone(firstEnemy()->pos, minR, maxR, dir, zone))
        target = firstEnemy();
    else
        target = alternateEnemyInZone(minR, maxR, dir, zone);
    if (target)
        gameAttackResolver(target, this, (float)minDamage, (float)maxDamage, kind, 0, 0, flagsArg, weapon, false);
}

// Teleports `obj` up to `dist` away: from its heading it turns in steps (either way, at random) through 32 directions and takes
// the farthest one that is clear and level; it then faces `lookAt`, when there is one.
void RandomTeleportSpell(GameObject *obj, Point3 *lookAt, float dist)
{
    int step = 0x800;
    if (syncRand() & 1)
        step = -0x800;
    Point3 start = obj->pos;
    start.z += 12.0f;
    short bestAng = obj->heading;
    short ang = bestAng;
    float bestHit = 0.0f;
    Point3 dest;
    for (int tries = 0; tries < 32; tries++) {
        dest.x = start.x + icos(ang) * dist;
        dest.y = start.y + isin(ang) * dist;
        dest.z = start.z;
        Point3 delta = dest - start;
        float hit = worldHitscan(world, start, delta, 1200.0f, 0);
        if (hit < 0.0f || hit > 1.0f)
            hit = 1.0f;
        if (hit > bestHit) {
            dest.x = start.x + icos(ang) * dist * hit;
            dest.y = start.y + isin(ang) * dist * hit;
            dest.z = start.z;
            float h = worldFindHeight(world, dest, obj->radius);
            if (obj->pos.z - 12.0f < h && h < obj->pos.z + 12.0f) {
                bestHit = hit;
                bestAng = ang;
            }
        }
        if (bestHit == 1.0f)
            break;
        ang = ang + step;
    }
    dest.x = obj->pos.x + icos(bestAng) * dist * bestHit;
    dest.y = obj->pos.y + isin(bestAng) * dist * bestHit;
    dest.z = obj->pos.z;
    obj->pos = dest;
    objectUpdateInGrid(obj);
    if (lookAt)
        obj->heading = iatan2(lookAt->y - obj->pos.y, lookAt->x - obj->pos.x);
}

void Creature::slideBack(float dt)
{
    float zero = 0.0f;
    if (zero < dt) {
        if (slideSpeed == zero)
            return;
        if (flags & 2)
            return;
        float px = icos(hurtDir) * slideSpeed;
        float py = isin(hurtDir) * slideSpeed;
        Point3 push;
        push.z = zero;
        px = px * dt;
        py = py * dt;
        push.x = px;
        push.y = py;
        Point2 saved = vel;
        Point2 noneBuf;
        Point2 *none = &noneBuf;
        none->x = zero;
        noneBuf.y = zero;
        vel = *none;
        short savedTurn = turnRate;
        turnRate = 0;
        int hit = move2(push);
        vel = saved;
        turnRate = savedTurn;
        if (zero < slideSpeed)
            slideSpeed = slideSpeed - 2.0f;
        if (slideSpeed < zero)
            slideSpeed = zero;
        if (quiet)
            return;
        if (hit & 3)
            return;
        for (int n = 0; n < 2; n++) {
            Point3 at;
            at.x = pos.x - radius * 0.5f + (float)((int)eRand() % (int)radius);
            at.y = pos.y - radius * 0.5f + (float)((int)eRand() % (int)radius);
            at.z = pos.z + (float)(int)(eRand() % 10);
            Point3 dirBuf;
            inSphere(this, &dirBuf);
            dirBuf.x = dirBuf.x * 10.45f;
            dirBuf.y = dirBuf.y * 10.45f;
            dirBuf.z = dirBuf.z * 10.45f;
            Point3 p;
            p.x = (float)((int)(eRand() % 12) - 6) + at.x;
            p.y = (float)((int)(eRand() % 12) - 6) + at.y;
            p.z = (float)((int)(eRand() % 12) - 6) + at.z;
            if (levelFlags & 0x100)
                addEffect(0x11, p);
            else
                P_AddParticle(&fxDust, &p, &dirBuf, 0.0f);
        }
    }
}

// Three sweeps of `radius` along `ang`: from the point itself and from the points a `lateral` distance to
// either side; the result is the shortest fraction (0..1) any of them gets. The probes are pathIsClear expanded
// inline (probePath); `from` is used through `&from` so no extra copy of it is made.
float Creature::pathIsClearForRadius(Point3 from, float lateral, short ang, float radius)
{
    Point3 *pf = &from;
    Point3 left = *pf;
    Point3 right = *pf;
    left.x = pf->x + icos(ang - 0x4000) * lateral;
    left.y = pf->y + isin(ang - 0x4000) * lateral;
    right.x = pf->x + icos(ang + 0x4000) * lateral;
    right.y = pf->y + isin(ang + 0x4000) * lateral;
    float result = probePath(this, *pf, ang, radius);
    float r = probePath(this, left, ang, radius);
    if (r < result)
        result = r;
    r = probePath(this, right, ang, radius);
    if (r < result)
        result = r;
    return result;
}

inline float length3(const Point3 &a) { return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); }

// Walk towards `target`, steering round walls and, when the straight line is blocked, following route
// points; also notices when the creature is stuck and moves it to an empty spot. Returns 1 when already
// there.
int Creature::steerAndRouteToPosition(Point3 target)
{
    Point3 dest = target;
    Point3 *me = &pos;
    Point3 d = target - *me;
    float dist = length3(d);
    if (dist < radius)
        return 1;
    if (!((frameNm ^ frameSlot) & 7) && dist < radius + radius) {
        int a = iatan2(d.y, d.x) - heading;
        a = a < 0 ? -a : a;
        if (a >= 0x4001)
            return 1;
    }
    Point3 from(pos.x, pos.y, pos.z + 13.0f);
    float clear = worldHitscan(world, from, d, 1.1f, 3);
    if (!processing && !((frameNm ^ frameSlot) & 7)) {
        float reach = radius + 10.0f;
        steer = wallAndObjectSteering(this, dist > reach ? reach : dist, radius + radius, 0);
    }
    if (steer.x != 0.0f && steer.y != 0.0f) {
        dest = steer;
        dest.x = dest.x + pos.x;
        dest.y = dest.y + pos.y;
        dest.z = dest.z + pos.z;
    } else {
        if (stuckCheckFrame > stunStart) {
            clear = 0.5f;
            if (!routeSideFlag)
                clear = 1.5f;
        }
        if (0.0f <= clear && clear <= 1.0f) {
            dest = getCurrentRoutePoint();
            for (int tries = 0; tries < 16; tries++) {
                if (dest.x == -1.0f || dist2D(&dest, &pos) < radius || routeRetryFrame < frameNm) {
                    routeRetryFrame = frameNm + 180;
                    getNextRoutePoint(&dest, target, radius, 0.0f, 0);
                    if (dest.x == -1.0f)
                        break;
                } else
                    break;
            }
            if (dest.x == -1.0f)
                dest = target;
        }
    }
    int turn = (short)turnToFace(0, dest);
    turn = turn < 0 ? -turn : turn;
    float speed = moveSpeed;
    if (turn >= 0x3E81) {
        Point2 *pv = &vel;
        speed = speed * 0.5f;
        pv->x = pv->x * 0.5f;
        pv->y = pv->y * 0.5f;
    }
    if (slowPct > 0 && slowPct <= 0x3C)
        speed = speed * ((float)(0x3C - slowPct) * 0.016666666f);
    Point3 mv = Point3((icos(heading) * speed), (isin(heading) * speed), 0);
    move2(mv);
    if (cutMode || distSq(&pos, (&lastPos)) > 5.0f) {
        lastPos = pos;
        lastMoveFrame = stunStart;
    } else if (stuckCheckFrame < stunStart && lastMoveFrame < stunStart - 300) {
        stuckCheckFrame = stunStart + 240;
        if (0.0f <= clear && clear <= 1.0f)
            routeSideFlag = 0;
        else
            routeSideFlag = 1;
    } else if (stuckCheckFrame == stunStart && lastMoveFrame < stunStart - 300) {
        char found = 0;
        Point3 spot = objectFindEmptySpot(pos, 0x48, (int)radius, &found);
        if (found) {
            pos = spot;
            objectUpdateInGrid(this);
        }
    }
    return 0;
}

// Moves towards `target`, steering round walls and objects; slower in sharp turns and when slowed. Returns 1 once it is
// there, or close enough with the target behind it.
int Creature::steerToPosition(Point3 target)
{
    Point3 dest = target;
    Point3 d = target - pos;
    float dist = sqrtf(dot(d, d));
    if (dist < radius)
        return 1;
    if (!((frameNm ^ frameSlot) & 7) && dist < radius + radius) {
        int a = iatan2(d.y, d.x) - heading;
        a = a < 0 ? -a : a;
        if (a >= 0x4001)
            return 1;
    }
    if (!processing && !((frameNm ^ frameSlot) & 0x1F)) {
        float reach = radius + 10.0f;
        steer = wallAndObjectSteering(this, dist > reach ? reach : dist, radius + radius, 0);
    }
    if (steer.x != 0.0f && steer.y != 0.0f) {
        dest = steer;
        dest.x = dest.x + pos.x;
        dest.y = dest.y + pos.y;
        dest.z = dest.z + pos.z;
    }
    int turn = (short)turnToFace(0, dest);
    turn = turn < 0 ? -turn : turn;
    float speed = moveSpeed;
    if (turn >= 0x3E81) {
        Point2 *pv = &vel;
        speed = speed * 0.5f;
        pv->x = pv->x * 0.5f;
        pv->y = pv->y * 0.5f;
    }
    if ((unsigned)((unsigned char)slowPct - 1) < 0x3C)
        speed = speed * ((float)(0x3C - slowPct) * 0.016666666f);
    Point3 mv(icos(heading) * speed, isin(heading) * speed, 0.0f);
    move2(mv);
    return 0;
}


// Common fields, then for a dead creature its death animation looked up by name in the resource map (the
// loop runs on a plain index: the entry is used again after it), the Orc tweak, boss extras and the packed
// flag byte. Creature::msg_save is the mirror.
int Creature::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    chunkSet = ((int *)buf)[-1];
    buf += 4;
    hitPoints = ((int *)buf)[-1];
    buf += 4;
    showName = (char *)objectSaveGetFromStringPool(((int *)buf)[-1]);
    setActiveChunks();
    if (hitPoints <= 0) {
        state = 10;
        flags |= 0x2009;
        objectRemoveFromRunList(this);
        buf += 4;
        const char *name = objectSaveGetFromStringPool(((int *)buf)[-1]);
        if (name) {
            int i;
            for (i = 1; resources[i].id; i++) {
                if (!strcmp((const char *)resources[i].id, name))
                    break;
            }
            if (resources[i].id) {
                animInitState(&animation);
                animAdd(&animation, (AnimationHeader *)resources[i].anim, 4);
                animSetToEnd(&animation);
                death();
            }
        }
        if (typeid(*this) == typeid(Orc))
            c28 = 0x46;
    }
    if (flags64 & 1) {
        buf += 4;
        maxHitPoints = ((int *)buf)[-1];
        buf += 4;
        int boss = ((int *)buf)[-1];
        miniboss = boss;
    }
    buf += 1;
    int busy = buf[-1];
    processing = busy;
    buf += 1;
    int bits = buf[-1];
    if (bits & 1)
        flags64 |= 0x1000000;
    if (bits & 2)
        flags64 |= 0x100000000LL;
    if (bits & 4)
        flags64 |= 0x400000;
    if (bits & 8)
        flags64 |= 0x800000;
    buf += 2;
    return buf - start;
}

// Saved state: chunk set, hit points, dialog string, (for a dead creature) the name of its death animation,
// (miniboss) max hit points and miniboss kind, processing, and the flag bits. msg_load reads the same layout.
int Creature::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = chunkSet;
    buf += 4;
    *(int *)buf = (int)hitPoints;
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(showName);
    buf += 4;
    if (hitPoints <= 0) {
        AnimData *cur = animation.slots[animation.count - 1].anim;
        int i;
        for (i = 1; resources[i].id; i++) {
            if (resources[i].anim == cur)
                break;
        }
        if (resources[i].id)
            *(int *)buf = objectSaveAddToStringPool((const char *)resources[i].id);
        else
            *(int *)buf = -1;
        buf += 4;
    }
    if (flags64 & 1) {
        *(int *)buf = (int)maxHitPoints;
        buf += 4;
        *(int *)buf = miniboss;
        buf += 4;
    }
    *buf = processing;
    buf += 1;
    long long f = flags64;
    char bits = 1;
    if (!(f & 0x1000000))
        bits = 0;
    if (f & 0x100000000LL)
        bits |= 2;
    if (f & 0x400000)
        bits |= 4;
    if (f & 0x800000)
        bits |= 8;
    *buf = bits;
    buf += 1;
    *(short *)buf = 0;
    buf += 2;
    return buf - start;
}

// The flag word is widened to 64 bits (retail keeps it in a 64-bit register).
// Kept at the end of the file: defined before msg_poke it changes msg_poke's code in the real (no-draft) build,
// although tools/match.py (which compiles the drafts too) still says OK.
int Creature::isEnemy(GameObject *o)
{
    long long f;
    if (!o)
        return 0;
    if (o == this)
        return 0;
    f = o->flags;
    if (!(f & 0x60))
        return 0;
    if (f & 8)
        return 0;
    if (charmTimer) {
        if (f & 0x40)
            return 0;
        if (((Creature *)o)->charmTimer)
            return 0;
    } else if (!(f & 0x40) && !((Creature *)o)->charmTimer)
        return 0;
    if (f & 0x20) {
        long long v = ((Creature *)o)->flags64;
        if (v & 0x4000000)
            return 0;
        if (v & 0x800)
            return 0;
    }
    return (f & 0x40) ? 2 : 1;
}

// The particles of the unit.
#define CUTMODE_DECLARED
#include "particle.h"
extern ParticleDef trailParticleSpark asm("trailParticleSpark_004E2080");
ParticleDef trailParticleSpark(200, 200, 150, 300, 200, 175, 100, 0, 2.0f, 5.0f, -20.0f, 1, 2, 2, 0);
extern ParticleDef slamParticle asm("slamParticle_004E20D0");
ParticleDef slamParticle(228, 150, 150, 150, 255, 0, 0, 0, -8.0f, 15.0f, -0.0f, 2, 2, 6, 0);
