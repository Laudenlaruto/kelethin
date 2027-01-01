// msg_save / msg_load of objects that persist a single field. They return the number of bytes written/read.
//
// Retail increments the buffer parameter itself and subtracts a saved copy (`move v0,a1 ... subu v0,a1,v0`); GCC only
// keeps it that way when the copy `start` is a separate variable and the *parameter* is advanced.

#include "gameobject.h"
int DoorSecret::msg_save(char *buf)
{
    char *start = buf;
    *buf = open;
    buf += 1;
    return buf - start;
}

int FloorSwitch::msg_save(char *buf)
{
    char *start = buf;
    *buf = isPressed;
    buf += 1;
    return buf - start;
}

#define LOAD(p, t) (p += sizeof(t), ((t *)p)[-1])

int FloorSwitch::msg_load(char *buf)
{
    char *start = buf;
    isPressed = LOAD(buf, signed char);
    return buf - start;
}

int FallPlatform::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = startsPath;
    buf += 4;
    return buf - start;
}

int FallPlatform::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    int v = ((int *)buf)[-1];
    startsPath = v;
    return buf - start;
}

int Counter::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = count;
    buf += 4;
    return buf - start;
}

int Counter::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    count = ((int *)buf)[-1];
    return buf - start;
}

int Gold::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = amount;
    buf += 4;
    return buf - start;
}

int Gold::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    amount = ((int *)buf)[-1];
    return buf - start;
}

int Shooter::msg_save(char *buf)
{
    char *start = buf;
    *(short *)buf = kind;
    buf += 2;
    return buf - start;
}

int Shooter::msg_load(char *buf)
{
    char *start = buf;
    buf += 2;
    int v = ((short *)buf)[-1];
    kind = v;
    return buf - start;
}

int Torch::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = f8A;
    buf += 4;
    return buf - start;
}

int DoorSwing::msg_save(char *buf)
{
    char *start = buf;
    *(short *)buf = angle;
    buf += 2;
    *(short *)buf = side;
    buf += 2;
    *(float *)buf = speed;
    buf += 4;
    return buf - start;
}

int RollDoor::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = opening;
    buf += 4;
    *(int *)buf = door;
    buf += 4;
    *(float *)buf = speed;
    buf += 4;
    *(int *)buf = openFrames;
    buf += 4;
    return buf - start;
}

int Lever::msg_save(char *buf)
{
    char *start = buf;
    *(float *)buf = level;
    buf += 4;
    *(int *)buf = flags;
    buf += 4;
    *buf = dir;
    buf += 1;
    *buf = active;
    buf += 1;
    return buf - start;
}

int Savepoint::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = saving ? saving : litFrames;
    buf += 4;
    *buf = saved;
    buf += 1;
    *buf = playersLeft;
    buf += 1;
    return buf - start;
}

