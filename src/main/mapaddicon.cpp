// map::addIcon (main/map), on its own.
#include "map.h"
#include "gameobject.h"

extern "C" int sscanf(const char *, const char *, ...);
extern "C" int sprintf(char *, const char *, ...);
extern "C" int strcmp(const char *, const char *);
extern "C" int strncmp(const char *, const char *, __SIZE_TYPE__);
extern "C" char *strcpy(char *, const char *);

// Puts an icon on the map. The flat arrows are turned with the thing they stand for.
int map::addIcon(Point3 *pos, int ladderUp, char *icon, int heading, char *offset, char *halfSize, char *value, char *script)
{
    char name[256];
    float dx = 0.0f, dy = 0.0f;
    int half = 0;
    if (icon) {
        if (offset)
            sscanf(offset, "%f,%f", &dx, &dy);
        if (halfSize)
            sscanf(halfSize, "%d", &half);
        if (strncmp(icon, "flat", 4) == 0) {
            int way = -1;
            if (strcmp(icon, "flatup") == 0)
                way = 0;
            else if (strcmp(icon, "flatrght") == 0)
                way = 1;
            else if (strcmp(icon, "flatdown") == 0)
                way = 2;
            else if (strcmp(icon, "flatleft") == 0)
                way = 3;
            way -= heading / 16384;
            way += 4;
            way %= 4;
            switch (way) {
            case 0:
                strcpy(name, "flatup.tex");
                break;
            case 1:
                strcpy(name, "flatrght.tex");
                break;
            case 2:
                strcpy(name, "flatdown.tex");
                break;
            case 3:
                strcpy(name, "flatleft.tex");
                break;
            }
        } else {
            sprintf(name, "%s.tex", icon);
        }
        iconList[iconListCount].pos.x = pos->x;
        iconList[iconListCount].pos.y = pos->y;
        iconList[iconListCount].pos.x += dx;
        iconList[iconListCount].pos.y += dy;
        iconList[iconListCount].picture = (_texture *)lumpFindResource("mapicons.lmp", name);
        iconList[iconListCount].turns = ladderUp;
        iconList[iconListCount].size = half ? 0.65f : 1.0f;
        iconList[iconListCount].value = value;
        iconList[iconListCount].script = script;
        iconListCount++;
    }
#ifdef FAYDARK_PC
    return 0;                   // the original returns nothing
#endif
}
