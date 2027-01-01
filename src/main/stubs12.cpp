// Small helpers: byte swap, door triggers, jump gate and dialog queries.
#include "../ptrint.h"
#include "sound.h"
#include "creature.h"

#include "gameobject.h"
#include "select.h"

extern "C" void *memcpy(void *dst, const void *src, __SIZE_TYPE__ n);

extern int jumping;
extern char jumpGateDestCount;
extern char jumpGateEntries[];
extern int drawFrameNm;
extern signed char hairStyleSetting[];

void objectAddToRunList(GameObject *o);
void objectRemoveFromRunList(GameObject *o);
void engineRemoveTask(void (*fn)());
void jumpGateTaskRun();
void jumpGateTaskDraw();

char **backtrace(char **p, char **limit)
{
    p--;
    while (p >= limit && *p != 0)
        p--;
    return p + 1;
}

int convertEnd(int v)
{
    unsigned int x = v;
    unsigned int lo = (x & 0xFF00) << 8;
    unsigned int mid = (x >> 8) & 0xFF00;
    unsigned int top = x >> 24;
    unsigned int result = x << 24;
    result |= lo;
    result |= mid;
    result |= top;
    return result;
}

void WaterSpout::msg_draw()
{
    drawn = 0;
    if (!listed) {
        objectAddToRunList(this);
        listed = 1;
    }
}

void Candle::msg_draw()
{
    drawn = 0;
    if (!listed) {
        objectAddToRunList(this);
        listed = 1;
    }
}

void Candle2::msg_draw()
{
    drawn = 0;
    if (!listed) {
        objectAddToRunList(this);
        listed = 1;
    }
}

void DoorSecret::msg_trigger(int id)
{
    if (flags & 0x100000)
        msg_poke(0);
}

void MissileTrap::msg_trigger(int on)
{
    if (on)
        objectAddToRunList(this);
    else
        objectRemoveFromRunList(this);
}

void DoorSwing::msg_trigger(int id) { msg_poke(-10); }
void RollDoor::msg_trigger(int id) { msg_poke(0); }

int getHairStyle(int i) { return hairStyleSetting[i] + targets[i].bald; }

void jumpGateClear()
{
    if (!jumping) {
        engineRemoveTask(jumpGateTaskRun);
        engineRemoveTask(jumpGateTaskDraw);
    }
}

int soundGetDialogSize(char *name)
{
    DialogDirEntry *d = soundFindDialog(name);
    if (d)
        return d[1].start - d->start;
    return (int)(ptrint)d;     // 0
}

int soundGetNmQueued(int i) { return stream[i].count; }

