// Wheel::Wheel (unit main/Vehicle), on its own.
#include "vehicle.h"

extern "C" char *strcpy(char *, const char *);
extern "C" char *strstr(const char *, const char *);
void objectAddToRunList(GameObject *o);

// A wheel of `vehicle`: loads the model named `name` (and its texture, the same name with ".tex") from the vehicle's lump
// and takes its size from the model's bounding box.
Wheel::Wheel(char *name, int driven, float steer, Vehicle *vehicle, int index) : GameObject(vehicle->pos, 0, 0)
{
    int minX, minY, minZ, maxX, maxY, maxZ;
    char buf[0x80];
    flags |= 0x4001;
    this->vehicle = vehicle;
    strcpy(buf, name);
    strcpy(strstr(buf, ".vif"), ".tex");
    model = (_modelHeader *)lumpFindResource(this->vehicle->lump, name);
    texture = (_texture *)lumpFindResource(this->vehicle->lump, buf);
    drawFlags = modelGetActiveChunks(model, 0);
    objectAddToRunList(this);
    c28 = 0x18;
    radius = 24.0f;
    modelGetBoundingBox(model, drawFlags, &minX, &minY, &minZ, &maxX, &maxY, &maxZ);
    wheelRadius = (maxZ - minZ) / 2 / 39.0f;
    this->driven = driven;
    this->index = index;
    this->steer = steer;
    circumference = wheelRadius * 3.141592503f * 2.0f;
}
