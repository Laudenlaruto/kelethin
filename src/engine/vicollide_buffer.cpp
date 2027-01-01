// srs/VICollide: sweeping a sphere against a collision buffer, by buffer type.

#include "vicollide.h"

class VICollSphere;

int VICollide::Collide(VICollSphere &sphere, VICollBuffer &buffer)
{
    switch (buffer.type) {
    case 0:
        return CollideBufferV(sphere, buffer);
    case 1:
        return CollideBufferPackV(sphere, buffer);
    case 3:
        return CollideBufferPackVGF(sphere, buffer);
    }
    return -1;
}
