// VIClipStack: what lies outside the planes on top of the stack.
#include "viclipstack.h"

int VIClipStack::CullByTop(const VISphere &sphere)
{
    const VIClipEntry &top = entries[numEntries - 1];
    const VIPlane *plane = &planes[top.firstPlane];
    int count = top.numPlanes;
    for (int i = 0; i < count; i++) {
        if (sphere.c.Dot(plane->n) + plane->d > sphere.r)
            return 1;
        plane++;
    }
    return 0;
}
