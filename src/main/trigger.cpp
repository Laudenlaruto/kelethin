// Trigger (main/Trigger).
#include "trigger.h"
#include "net.h"

PushTrigger::PushTrigger(Point3 pos, int h, char **tags) : GameObject(pos, 0, tags)
{
    flags |= 0x10000B;
    heading = h;
    if (findTagInt("hasPhysics", 0))
        flags &= ~1;
    char *icon = findTagString("icon", 0);
    if (icon) {
        int ladderUp = 0;
        if (strcmp(icon, "laddup") != 0)
            ladderUp = strcmp(icon, "ladddown") != 0;
        char *offset = findTagString("iconOffset", 0);
        char *half = findTagString("iconHalfSize", 0);
        char *value = findTagString("iconValue", 0);
        char *script = findTagString("iconScript", 0);
        map::addIcon(&pos, ladderUp, icon, h, offset, half, value, script);
    }
}

// The smaller and the larger of two, by the EE's own instructions (as in camera.cpp).
// FAKEMATCH: min.s and max.s through inline assembly; in retail (0x1d1524..0x1d1534) all four stand before the store of the script (0x1d1538),
// where it does not go when a minimum in C++ makes them.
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

static inline float maxF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a > b ? a : b;
#else
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// The zone reaches from the position by the tags "w" and "h"; "t" names the script.
Trigger::Trigger(Point3 pos, char **tags) : GameObject(pos, 0, tags)
{
    float w = findTagInt("w", 0);
    float h = -findTagInt("h", 0);
    flags = 3;
    script = findTagString("t", 0);
    float x2 = this->pos.x + w;
    float y2 = this->pos.y + h;
    zoneMin.x = minF(this->pos.x, x2);
    zoneMin.y = minF(this->pos.y, y2);
    zoneMax.x = maxF(this->pos.x, x2);
    zoneMax.y = maxF(this->pos.y, y2);
    objectAddToMediumRunList(this);
    activator = -1;
}

// Once, finds the TriggerParams partner placed in the zone; then every frame tests the players against the zone and
// runs the script (or "not<script>") when the state flips. The box corners go through locals so the float registers
// come out like retail's (rasolve: the first z constant had to be allocated first).
void Trigger::msg_run()
{
    int who = 0;
    GameObject *found[136];
    if (!scanned) {
        Point3 lo;
        Point3 hi;
        Point3 *plo = &lo;
        Point3 *phi = &hi;
        float x0 = zoneMin.x;
        float y0 = zoneMin.y;
        float x1 = zoneMax.x;
        scanned = 1;
        float y1 = zoneMax.y;
        plo->x = x0;
        lo.y = y0;
        lo.z = (-1.2e+4f);
        phi->x = x1;
        hi.y = y1;
        hi.z = 1.2e+4f;
        objectFindInBox(lo, hi, found, 0x80);
        for (int i = 0; found[i]; i++) {
            if (typeid(*found[i]) == typeid(TriggerParams)) {
                params = (TriggerParams *)found[i];
                ((TriggerParams *)found[i])->owner = this;
                break;
            }
        }
    }
    if (delay) {
        delay--;
        return;
    }
    activator = -1;
    int i = 0;
    int inside = 0;
    if (nmPlayers > 0) {
        do {
            GameObject *p = player[i].creature;
            if (p && objectInside(p)) {
                who = i;
                inside = 1;
                activator = who;
                break;
            }
            i++;
        } while (i < nmPlayers);
    }
    if (inside == state)
        return;
    int on = inside;
    int changed = 0;
    if (params && params->findTagInt("onOnly", 0)) {
        on = 1;
        changed = 1;
    }
    if (params && params->findTagInt("offOnly", 0)) {
        on = 0;
        changed = 1;
    }
    if (params)
        objectDoMyActions(params, on);
    currentRunningObject = this;
    int result;
    if (on) {
        activePlayer = who;
        result = scriptStart(script);
    } else {
        char buf[0xA0];
        sprintf(buf, "not%s", script);
        result = scriptStart(buf);
    }
    currentRunningObject = 0;
    state = inside;
    if (!changed)
        return;
    if (params && params->findTagInt("timeout", 0)) {
        if (delay == -1) {
            state = 0;
            return;
        }
        delay = params->findTagInt("timeout", 0) << 2;
    } else {
        if (params->findTagInt("needScriptHit", 0) && result == 0) {
            state = 0;
            return;
        }
        delay = -1;
    }
    state = 0;
}

int Trigger::objectInside(GameObject *o)
{
    int inside = 0;
    if (zoneMin.x <= o->pos.x && zoneMin.y <= o->pos.y && o->pos.x <= zoneMax.x && o->pos.y <= zoneMax.y)
        inside = 1;
    return inside;
}

// Advance the buffer parameter itself and subtract a saved copy; advancing a copy lets GCC fold the result to 5.
int Trigger::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = delay;
    buf += 4;
    *buf = state;
    buf += 1;
    return buf - start;
}

#define LOAD(p, t) (p += sizeof(t), ((t *)p)[-1])

int Trigger::msg_load(char *buf)
{
    char *start = buf;
    delay = LOAD(buf, int);
    state = LOAD(buf, char);
    return buf - start;
}


TriggerParams::TriggerParams(Point3 pos, char **tags) : GameObject(pos, 0, tags)
{
    flags |= 0x100003;
}

void TriggerParams::msg_trigger(int on)
{
    if (owner) {
        if (on)
            owner->delay = 0;
        else
            owner->delay = -1;
    }
}

int PushTrigger::msg_getPokeName(unsigned short *buf, int who)
{
    int i;
    char *key;

    for (i = 0; (key = findTagString("key", i)) != 0; i++) {
        if (scriptStart(key) == 0) {
            char *msg = findTagString("lockMessage", 0);
            if (msg)
                ustrcpy(buf, textGetString(msg));
            else
                *buf = 0;
            return 0;
        }
    }
    if (findTagString("message", 0))
        ustrcpy(buf, textGetString(findTagString("message", 0)));
    else
        *buf = 0;
    return 1;
}


void PushTrigger::msg_poke(int who)
{
    if (findTagString("action", 0)) {
        objectDoMyActions(this, findTagInt("offOnly", 0) == 0);
        if (findTagInt("once", 0))
            delete this;
    }
}
