// The automap (main/map): a namespace of functions over file-level state.
// GCC 2 mangles its globals like class statics (`_3map$revealed`).
#ifndef MAP_H
#define MAP_H

#include "point.h"

struct _worldHeader;
struct _texture;

namespace map {
extern float mapOffset[2];      // where the map's origin sits on the screen
extern int revealed;            // the whole map has been revealed
extern int mapwidth;
extern int mapheight;
void revealEntireMap(void);
extern int autoMapBitsSize;     // what writeMap writes

// Two bytes a tile, 216 tiles a row.
struct Tile {
    unsigned char kind;
    unsigned char low : 4;
    unsigned char seen : 4;     // how much of the tile has been seen
};
extern Tile maptiles[216][216];

struct Icon {
    Point2 pos;
    _texture *picture;          // 0x08
    int turns;                  // 0x0C: it turns with the map
    float size;                 // 0x10
    char *value;                // 0x14
    char *script;               // 0x18
};
extern Icon iconList[];
extern int iconListCount;      // icons in the current level's list

void init(int level);
int isRevealed();
int willDraw(_worldHeader *world, float scale);
void earlyInit(_worldHeader *world);
void writeMap(unsigned char *out);
void readMap(unsigned char *in);
void revealMap(Point3 at);
void worldToMap(Point2 *in, float *x, float *y);
int addIcon(Point3 *pos, int ladderUp, char *icon, int heading, char *offset, char *halfSize, char *value, char *script);
}

#endif
