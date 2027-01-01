// The state the weapon effects (main/GutChunk: fxRunWeapon and friends) keep per weapon in a player.
#ifndef FX_H
#define FX_H

#include "item.h"

#ifdef FXWEAPON_RUN             // fxrunweapon.cpp
struct fxWeaponState {
    Matrix34 mat;               // 0x00: where the weapon was the frame before
    int swingFrame;             // 0x30: the last frame of a swing
    int lightning;              // 0x34: the lightning of an electric weapon
    int swoosh;                 // 0x38: the trail behind a swing
    char swingFrames;           // 0x3C: how long it is swung already (up to 100)
    char bloodKind;             // 0x3D: what drips off it: 1 blood, 2 ectoplasm, 3 slime
    char blood;                 // 0x3E: how much of it is left
};
#else
struct fxWeaponState {
    char pad00[0x24];
    Point3 prevTip;             // 0x24: where the attachment point of the weapon was the frame before
    int f30[4];
};
#endif

struct _modelHeader;
struct AnimationState;
struct Matrix34;
void fxRunWeapon(item::description *d, _modelHeader *m, fxWeaponState *st, Point3 at, short heading, _modelHeader *m2,
                 AnimationState *a, float f0, int i0, int i1, float f1, Matrix34 *mat);

#endif
