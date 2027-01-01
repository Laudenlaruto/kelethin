// VIZoneRoom: clearing it, what it holds, and the planes of its doors.
#define VIPLANE_CTOR
#include "../ptrint.h"
#include "viworld.h"

int VIZoneRoom::Clear()
{
    if (actors.Clear() < 0 || statics.Clear() < 0)
        return -1;
    if (data)
        delete[] data;
    flags = 0;
    bounds.min.Set(0.0f, 0.0f, 0.0f);
    bounds.max.Set(0.0f, 0.0f, 0.0f);
    sprite = -1;
    stamp = 0;
    renderStamp = 0;
    spriteID = 0;
    spriteTransfer = -1;
    paletteID = 0;
    paletteTransfer = -1;
    tableTransfer = -1;
    portalCount = 0;
    portalMax = 0;
    vertexCount = 0;
    vertexMax = 0;
    portals = 0;
    vertices = 0;
    destRoom = -1;
    first = -1;
    last = -1;
    dataSize = 0;
    data = 0;
    return 0;
}

int VIZoneRoom::Init(int newPortals, int newVertices, unsigned int newSprite, unsigned int newPalette, VIBBox &newBounds)
{
    flags |= 2;
    bounds = newBounds;
    sprite = -1;
    spriteID = newSprite;
    paletteID = newPalette;
    portalCount = 0;
    portalMax = newPortals;
    vertexCount = 0;
    vertexMax = newVertices;
    if (CalcDataSize() < 0 || Allocate() < 0)
        return -1;
    portals = (VIZonePortal *)(data + (ptrint)portals);
    vertices = (VIVect3 *)(data + (ptrint)vertices);
    return 0;
}

// The plane of a polygon with any number of corners, by the areas of its three shadows.
int VIZoneRoom::CalcPortalPlane(int index)
{
    VIPlane plane;
    VIVect3 previous;
    VIVect3 current;
    VIVect3 center;
    plane.n.Set(0.0f, 0.0f, 0.0f);
    plane.d = 0.0f;
    int i = portals[index].first;
    int end = i + portals[index].count;
    int before = end - 1;
    current = vertices[before];
    for (; i != end; i++) {
        previous = current;
        current = vertices[i];
        plane.n[0] += (current[1] - previous[1]) * (current[2] + previous[2]);
        plane.n[1] += (current[2] - previous[2]) * (current[0] + previous[0]);
        plane.n[2] += (current[0] - previous[0]) * (current[1] + previous[1]);
        center += current;
    }
    if (plane.n.Normalize() == 0.0f) {
        plane.d = 0.0f;
    } else {
        center *= 1.0f / portals[index].count;
        plane.d = -plane.n.Dot(center);
    }
    portals[index].plane = plane;
    return 0;
}
