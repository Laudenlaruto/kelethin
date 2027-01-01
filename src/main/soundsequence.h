// The sequences of sounds that follow an animation (units main/soundFlushCommandBuffer and main/soundStartDialogStream).
#ifndef SOUNDSEQUENCE_H
#define SOUNDSEQUENCE_H

#include "list.h"
#include "item.h"              // Point3
#include "animationstate.h"

struct SequenceSlot {           // 0x4C bytes: an animation whose sounds are playing
    AnimationState state;       // 0x00: the animation whose events are the sounds; a count of 0 = a free slot
    ListHead owner;             // 0x28
    Point3 pos;                 // 0x2C
    unsigned short id;          // 0x38
    char fixed;                 // 0x3A: 1 when it follows no object
    char paused;                // 0x3B
    char f3C;
    char pad3D[3];
    float volume;               // 0x40
    float near;                 // 0x44
    float far;                  // 0x48
};

extern SequenceSlot sequence[];

// A sound waiting for its frame (a free slot has frame 0).
struct DelaySound {             // 0x24 bytes
    struct _vagHeader *vag;            // 0x00
    Point3 pos;                 // 0x04
    float rate;                 // 0x10
    float volume;               // 0x14
    int frame;                  // 0x18
    int sequence;               // 0x1C
    char positioned;            // 0x20
    char pad21[3];
};

extern DelaySound delaySoundList[];   // 32 of them

#endif
