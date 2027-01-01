// VICamera: where it stands, where it looks, and the matrices and the space that follow from that.
#ifndef VICAMERA_H
#define VICAMERA_H

#include "vimath.h"
#include "vifrustum.h"

class VIRaster;

class VICamera {
public:
    int Init(VIRaster &raster, const VIVect3 &at, const VIVect3 &direction, float newFov, float newAspect, float newNear, float newFar);
    int operator()(VIVect3 &at, VIVect3 &direction);
    int operator()(VIVect3 &at, VIVect3 &x, VIVect3 &y, VIVect3 &z);
    int operator()(VIRaster &raster, float newFar);
    int operator()(VIRaster &raster, VIVect3 &at, VIVect3 &direction, float newFar);
    int CalcAxes(const VIVect3 &along, VIVect3 &x, VIVect3 &y, VIVect3 &z);
    int Update(const VIVect3 &at, VIVect3 &x, VIVect3 &y, VIVect3 &z, VIMatrix44 &projection);
    int CalcFrustum(const VIMatrix44 &clipToView, const VIMatrix44 &viewToWorld);
    int CalcPick(const VIRaster &raster, const VIVect2I &at, float distance, VIVect3 &from, VIVect3 &to) const;
    int CalcPickFrustum(const VIRaster &raster, const VIRect &area, float distance, VIFrustum &frustum) const;

    const VIVect3 &Location() const { return location; }
    const VIVect3 &Direction() const { return direction; }
    const VIMatrix44 &WorldToView() const { return worldToView; }

    float nearClip;             // 0x000
    float farClip;              // 0x004
    VIVect3 direction;          // 0x008
    float fov;                  // 0x014: from the top to the bottom, in degrees
    float aspect;               // 0x018
    VIVect3 location;           // 0x01C
    VIMatrix44 worldToView __attribute__((aligned(16)));    // 0x030
    VIMatrix44 viewToClip;      // 0x070
    VIMatrix44 viewToWorld;     // 0x0B0
    VIMatrix44 worldToClip;     // 0x0F0
    VIFrustum frustum;          // 0x130
};

#endif
