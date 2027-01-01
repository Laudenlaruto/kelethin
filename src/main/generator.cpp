// Generator (main/Generator).
#include "generator.h"
#include "vec.h"

void objectAddToSlowRunList(GameObject *o);

// flags64 is updated after createdFrame so its temporary is allocated after the vtable address.
Generator::Generator(Point3 pos, short h, char **tags) : Creature(pos, h, 0, 8.0f, tags)
{
    c28 = 0x14;
    flags |= 9;
    radius = 20.0f;
    createdFrame = frameNm;
    flags64 |= 0x4000000;
    damageTaken = 0;
    active = 0;
    state = 0;
    setParameters(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1);
    spawnName = findTagString("generator", 0);
    if (findTagInt("triggerable", 0))
        spawnFlags |= 1;
    if (findTagInt("radiustrigger", 0))
        spawnFlags |= 2;
    interval = 600;
    f3C8 = stunStart;
    f3CC = 4;
    spawned.first = 0;
    saved = 0;
    objectAddToSlowRunList(this);
    if (strcasecmp(spawnName, "ant") == 0)
        spawnFlags |= 2;
}

void Generator::msg_trigger(int id)
{
    if (spawnFlags & 1) {
        Creature *c = (Creature *)objectCreateByName(spawnName, pos, heading, 0);
        if (c)
            c->flags64 |= 0x01000000;
    }
    Creature::msg_trigger(id);
}

void Generator::setState(int s)
{
    if (setStateProcessing(&s))
        return;
    switch (s) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
        break;
    case 5:
    case 8:
    case 9:
    case 10:
        s = state;
        break;
    }
    state = s;
}

int Generator::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = state;
    buf += 4;
    *(int *)buf = saved;
    buf += 4;
    return buf - start;
}

#define LOAD(p, t) (p += sizeof(t), ((t *)p)[-1])

int Generator::msg_load(char *buf)
{
    char *start = buf;
    state = LOAD(buf, int);
    saved = LOAD(buf, int);
    return buf - start;
}

