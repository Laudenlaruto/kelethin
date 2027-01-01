// srs/VIClipStack: volumes on top of each other, each with its planes and corners.
#define VIPLANE_CTOR
#define VIVECT3_SUBSCALED
#include "vicamera.h"
#include "viclipstack.h"

int VIClipStack::PushBBox(VIBBox &box)
{
    VIClipEntry &entry = entries[numEntries];
    entry.firstPlane = numPlanes;
    entry.firstVertex = numVertices;
    planes[numPlanes].n.Set(1.0f, 0.0f, 0.0f);
    planes[numPlanes].d = -box.max[0];
    numPlanes++;
    planes[numPlanes].n.Set(-1.0f, 0.0f, 0.0f);
    planes[numPlanes].d = box.min[0];
    numPlanes++;
    planes[numPlanes].n.Set(0.0f, 1.0f, 0.0f);
    planes[numPlanes].d = -box.max[1];
    numPlanes++;
    planes[numPlanes].n.Set(0.0f, -1.0f, 0.0f);
    planes[numPlanes].d = box.min[1];
    numPlanes++;
    planes[numPlanes].n.Set(0.0f, 0.0f, 1.0f);
    planes[numPlanes].d = -box.max[2];
    numPlanes++;
    planes[numPlanes].n.Set(0.0f, 0.0f, -1.0f);
    planes[numPlanes].d = box.min[2];
    numPlanes++;
    vertices[numVertices][0] = box.min[0];
    vertices[numVertices][1] = box.min[1];
    vertices[numVertices][2] = box.min[2];
    numVertices++;
    vertices[numVertices][0] = box.max[0];
    vertices[numVertices][1] = box.min[1];
    vertices[numVertices][2] = box.min[2];
    numVertices++;
    vertices[numVertices][0] = box.min[0];
    vertices[numVertices][1] = box.max[1];
    vertices[numVertices][2] = box.min[2];
    numVertices++;
    vertices[numVertices][0] = box.max[0];
    vertices[numVertices][1] = box.max[1];
    vertices[numVertices][2] = box.min[2];
    numVertices++;
    vertices[numVertices][0] = box.min[0];
    vertices[numVertices][1] = box.min[1];
    vertices[numVertices][2] = box.max[2];
    numVertices++;
    vertices[numVertices][0] = box.max[0];
    vertices[numVertices][1] = box.min[1];
    vertices[numVertices][2] = box.max[2];
    numVertices++;
    vertices[numVertices][0] = box.min[0];
    vertices[numVertices][1] = box.max[1];
    vertices[numVertices][2] = box.max[2];
    numVertices++;
    vertices[numVertices][0] = box.max[0];
    vertices[numVertices][1] = box.max[1];
    vertices[numVertices][2] = box.max[2];
    numVertices++;
    entry.numPlanes = numPlanes - entry.firstPlane;
    entry.numVertices = numVertices - entry.firstVertex;
    numEntries++;
    return numEntries - 1;
}

int VIClipStack::PushFrustum(VICamera &camera)
{
    const VIFrustum &frustum = camera.frustum;
    VIClipEntry &entry = entries[numEntries];
    entry.firstPlane = numPlanes;
    entry.firstVertex = numVertices;
    for (int i = 1; i < 6; i++) {
        planes[numPlanes] = frustum.plane[i];
        numPlanes++;
    }
    vertices[numVertices] = camera.Location();
    numVertices++;
    vertices[numVertices] = frustum.vertex[4];
    numVertices++;
    vertices[numVertices] = frustum.vertex[5];
    numVertices++;
    vertices[numVertices] = frustum.vertex[6];
    numVertices++;
    vertices[numVertices] = frustum.vertex[7];
    numVertices++;
    entries[numEntries].numVertices = 5;
    entry.numPlanes = numPlanes - entry.firstPlane;
    entry.numVertices = numVertices - entry.firstVertex;
    numEntries++;
    return numEntries - 1;
}

// The camera's position with a polygon in front of it.
int VIClipStack::PushPortal(VICamera &camera, int count, VIVect3 *corners)
{
    VIVect3 direction;
    VIPlane side;
    VIClipEntry &entry = entries[numEntries];
    entry.firstPlane = numPlanes;
    entry.firstVertex = numVertices;
    planes[numPlanes] = camera.frustum.plane[1];
    numPlanes++;
    vertices[numVertices] = camera.Location();
    numVertices++;
    VIVect3 *previous = &corners[count - 1];
    for (int i = 0; i < count; i++) {
        VIVect3 *from = previous;
        previous = &corners[i];
        side(*from, corners[i], camera.Location());
        planes[numPlanes] = side;
        numPlanes++;
        direction = corners[i];
        direction -= camera.Location();
        float depth = direction.Dot(camera.direction);
        vertices[numVertices] = direction;
        vertices[numVertices] *= camera.farClip / depth;
        vertices[numVertices] += camera.Location();
        numVertices++;
    }
    entry.numPlanes = numPlanes - entry.firstPlane;
    entry.numVertices = numVertices - entry.firstVertex;
    numEntries++;
    return numEntries - 1;
}

int VIClipStack::PushPortal(VIVect3 &center, float radius, int count, VIVect3 *corners, VIPlane &plane)
{
    VIVect3 direction;
    VIPlane side;
    VIClipEntry &entry = entries[numEntries];
    entry.firstPlane = numPlanes;
    entry.firstVertex = numVertices;
    float distance = center.Dot(plane.n) + plane.d;
    planes[numPlanes].n = VIVect3(-plane.n.x, -plane.n.y, -plane.n.z);
    planes[numPlanes].d = -(radius - distance + plane.d);
    numPlanes++;
    vertices[numVertices] = center;
    numVertices++;
    VIVect3 *previous = &corners[count - 1];
    for (int i = 0; i < count; i++) {
        VIVect3 *from = previous;
        previous = &corners[i];
        side(*from, corners[i], center);
        planes[numPlanes] = side;
        numPlanes++;
        direction = corners[i];
        direction -= center;
        distance = direction.Dot(plane.n);
        vertices[numVertices] = direction;
        vertices[numVertices] *= radius / distance;
        vertices[numVertices] += center;
        numVertices++;
    }
    entry.numPlanes = numPlanes - entry.firstPlane;
    entry.numVertices = numVertices - entry.firstVertex;
    numEntries++;
    return numEntries - 1;
}

int VIClipStack::PushTranslatedFrustum(VICamera &camera, const VIVect3 &offset)
{
    const VIFrustum &frustum = camera.frustum;
    VIClipEntry &entry = entries[numEntries];
    entry.firstPlane = numPlanes;
    entry.firstVertex = numVertices;
    for (int i = 1; i < 6; i++) {
        planes[numPlanes] = frustum.plane[i];
        planes[numPlanes].d -= offset.Dot(planes[numPlanes].n);
        numPlanes++;
    }
    vertices[numVertices] = camera.Location();
    vertices[numVertices] += offset;
    numVertices++;
    vertices[numVertices] = frustum.vertex[4];
    vertices[numVertices] += offset;
    numVertices++;
    vertices[numVertices] = frustum.vertex[5];
    vertices[numVertices] += offset;
    numVertices++;
    vertices[numVertices] = frustum.vertex[6];
    vertices[numVertices] += offset;
    numVertices++;
    vertices[numVertices] = frustum.vertex[7];
    vertices[numVertices] += offset;
    numVertices++;
    entries[numEntries].numVertices = 5;
    entry.numPlanes = numPlanes - entry.firstPlane;
    entry.numVertices = numVertices - entry.firstVertex;
    numEntries++;
    return numEntries - 1;
}

// Retail runs over the planes with the number of vertices.
int VIClipStack::PushTranslatedVolume(int numCorners, VIVect3 *corners, int numSides, VIPlane *sides, const VIVect3 &offset)
{
    VIClipEntry &entry = entries[numEntries];
    entry.firstPlane = numPlanes;
    entry.firstVertex = numVertices;
    int i;
    for (i = 0; i < numCorners; i++) {
        vertices[numVertices] = corners[i];
        vertices[numVertices] += offset;
        numVertices++;
    }
    for (i = 0; i < numCorners; i++) {
        planes[numPlanes] = sides[i];
        planes[numPlanes].d -= offset.Dot(planes[numPlanes].n);
        numPlanes++;
    }
    entry.numPlanes = numPlanes - entry.firstPlane;
    entry.numVertices = numVertices - entry.firstVertex;
    numEntries++;
    return numEntries - 1;
}

int VIClipStack::ClipByTop(int count, VIVect3 *in, int &outCount, VIVect3 **out)
{
    int kept = 0;
    VIVect3 *to = &first[0];
    int flip = 1;
    float t;
    const VIClipEntry &top = entries[numEntries - 1];
    VIPlane *plane = &planes[top.firstPlane];
    int numPlanes = top.numPlanes;
    while (numPlanes) {
        VIVect3 *previous = &in[count - 1];
        float before = previous->Dot(plane->n) + plane->d;
        while (count) {
            float distance = in->Dot(plane->n) + plane->d;
            if (distance < 0.0f) {
                if (before > 0.0f) {
                    t = before / (before - distance);
                    *to = *in;
                    *to -= *previous;
                    *to *= t;
                    *to += *previous;
                    to++;
                    kept++;
                }
                *to = *in;
                to++;
                kept++;
            } else if (distance > 0.0f) {
                if (before < 0.0f) {
                    t = before / (before - distance);
                    *to = *in;
                    *to -= *previous;
                    *to *= t;
                    *to += *previous;
                    to++;
                    kept++;
                }
            }
            before = distance;
            previous = in;
            in++;
            count--;
        }
        if (!kept) {
            outCount = 0;
            *out = 0;
            return 0;
        }
        if (flip) {
            in = &first[0];
            to = &second[0];
        } else {
            in = &second[0];
            to = &first[0];
        }
        flip = 1 - flip;
        count = kept;
        kept = 0;
        plane++;
        numPlanes--;
    }
    outCount = count;
    *out = in;
    return 1;
}

int VIClipStack::CullByTop(const VIBBox &box)
{
    const VIClipEntry &top = entries[numEntries - 1];
    const VIPlane *plane = &planes[top.firstPlane];
    int count = top.numPlanes;
    VIVect3 corner;
    for (int i = 0; i < count; i++) {
        if (plane->n[0] >= 0.0f)
            corner[0] = box.min[0];
        else
            corner[0] = box.max[0];
        if (plane->n[1] >= 0.0f)
            corner[1] = box.min[1];
        else
            corner[1] = box.max[1];
        if (plane->n[2] >= 0.0f)
            corner[2] = box.min[2];
        else
            corner[2] = box.max[2];
        if (corner.Dot(plane->n) + plane->d > 0.0f)
            return 1;
        plane++;
    }
    return 0;
}
