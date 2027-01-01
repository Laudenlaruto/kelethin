// The sounds of an animation: AnimationHeader::events points at a table of these.
#ifndef ANIMSOUND_H
#define ANIMSOUND_H

struct animSound {              // 0x1C bytes
    int time;                   // 0x00: 0x7FFFFFFF behind the last one
    short sound;                // 0x04: index into the sounds of the animation; below 0 something else (-3: the body falls, -4: nothing)
    char pad06[2];
    signed char group;          // 0x08: 1 to 6: one of its group is chosen at random; 0: always plays
    char pad09;
    signed char pitch;          // 0x0A
    signed char pitchSpread;    // 0x0B: how far it may differ; also spreads the playback rate (powf)
    signed char volume;         // 0x0C
    signed char volumeSpread;   // 0x0D
    signed char delaySpread;    // 0x0E
    char pad0F[0x1C - 0x0F];
};

#endif
