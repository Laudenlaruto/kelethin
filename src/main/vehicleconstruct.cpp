// Vehicle::Vehicle (unit main/Vehicle), on its own.
#pragma implementation "vehicle.h"    // its type info comes out here
#include "vehicle.h"

extern "C" char *strcpy(char *, const char *);
extern "C" int sprintf(char *, const char *, ...);
extern "C" void *memset(void *, int, __SIZE_TYPE__);

void objectAddToRunList(GameObject *o);

Vehicle::Vehicle(Point3 at, short ang, char **tags, int placed) : GameObject(at, 0, tags)
{
    char name[0x20];
    char vif[0x80];
    char tex[0x80];
    strcpy(name, findTagString("lump", 0));
    sprintf(lump, "%s.lmp", name);
    sprintf(vif, "%s.vif", name);
    sprintf(tex, "%s.tex", name);
    flags |= 0x100001;
    if (!placed)
        pos.z = worldFindHeight(world, pos, 32.0f) + 19.5f;
    model = (_modelHeader *)lumpFindResource(lump, vif);
    texture = (_texture *)lumpFindResource(lump, tex);
    drawFlags = modelGetActiveChunks(model, 0);
    objectAddToRunList(this);
    seatCount = 4;
    addPassenger(-1);
    memset(seatLoad, 0, sizeof(seatLoad));
    locked = hold = 0;
    drivenWheels = 0;
    stackCount = wheelCount = 0;
    driver = -1;
    memset(spheres, 0, sizeof(spheres));
    memset(wheels, 0, sizeof(wheels));
    memset(riders, 0, sizeof(riders));
    for (int i = 0; i < 4; i++)
        seatOffset[i].x = seatOffset[i].y = seatOffset[i].z = 0.0f;
    index = vehicleCount;
    vehicleList[vehicleCount++] = this;
    processParams(this->tags);
    startPos = pos;
    startHeading = ang;
    heading = ang;
    gameLineInitPathState(&path, "path", &pos);
}

// The particles of the unit, and a point at zero.
#include "particle.h"
ParticleDef slideDustParticle(80, 80, 60, 60, 80, 80, 60, 0, 30.0f, 120.0f, 0.1f, 2, 0, 4, 0);
ParticleDef slideDustParticleDark(70, 70, 50, 60, 70, 70, 50, 0, 40.0f, 100.0f, 0.1f, 2, 0, 4, 0);
ParticleDef slideDustParticleBig(80, 80, 60, 60, 80, 80, 60, 0, 80.68f, 300.55f, 0.1f, 2, 0, 4, 0);
ParticleDef slideDustParticleBigDark(70, 70, 50, 60, 70, 70, 50, 0, 60.68f, 350.55f, 0.1f, 2, 0, 4, 0);
ParticleDef lavaGoopParticle(234, 61, 4, 128, 92, 88, 64, 22, 25.0f, 50.0f, -4.1f, 2, 1, 8, 0);
ParticleDef lavaSteamParticle(79, 65, 63, 81, 50, 40, 9, 12, 50.0f, 150.0f, -1.8f, 2, 0, 6, 0);
Point3 nullp(0.0f, 0.0f, 0.0f);
