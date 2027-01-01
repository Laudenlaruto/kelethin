// Vehicle::processParams (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"

extern "C" char *strcpy(char *, const char *);
extern "C" char *strstr(const char *, const char *);
extern "C" int sscanf(const char *, const char *, ...);

#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
#endif

// Reads the vehicle's parameters ("seatoffset1=x,y,z", "turret0=model.vif,x,y,z", "disable", "stack0=...").
void Vehicle::processParams(char **params)
{
    for (int i = 0; params[i]; i++) {
        int n;
        float x, y, z;
        if (strstr(params[i], "seatoffset")) {
            sscanf(params[i], "seatoffset%d=%f,%f,%f", &n, &x, &y, &z);
            seatOffset[n].x = x;
            seatOffset[n].y = y;
            seatOffset[n].z = z;
        } else if (strstr(params[i], "turret")) {
            char buf[0x40];
            sscanf(params[i], "turret%d=\"%[a-zA-Z0-9_-.]\",%f,%f,%f", &n, buf, &x, &y, &z);
            riders[n] = new Rider;
            riders[n]->offset.x = x;
            riders[n]->offset.y = y;
            riders[n]->offset.z = z;
            riders[n]->model = (_modelHeader *)lumpFindResource(lump, buf);
            strcpy(strstr(buf, ".vif"), ".tex");
            riders[n]->texture = (_texture *)lumpFindResource(lump, buf);
            riders[n]->chunks = modelGetActiveChunks(riders[n]->model, 0);
        } else if (strstr(params[i], "disable")) {
            hold = 1;
        } else if (strstr(params[i], "stack")) {
            sscanf(params[i], "stack%d=%f,%f,%f,%f,%f,%f", &n, &stacks[stackCount].at.x, &stacks[stackCount].at.y, &stacks[stackCount].at.z, &stacks[stackCount].dir.x, &stacks[stackCount].dir.y, &stacks[stackCount].dir.z);
            stackCount++;
        }
    }
}
