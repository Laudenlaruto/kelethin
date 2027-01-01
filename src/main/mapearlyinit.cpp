// map::earlyInit (main/map), on its own.
#include "map.h"
#include "world.h"

extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);

// The map as it lies in the level: where it is, how large, and its tiles row by row.
struct MapHeader {
    short x, y;
    short width, height;
    map::Tile tiles[1];
};

// Takes the map of a level, if it has one.
void map::earlyInit(_worldHeader *world)
{
    if (world->mapTexture == 0) {
        mapwidth = 0;
        mapheight = 0;
        return;
    }
    MapHeader *h = (MapHeader *)(void *)world->mapTiles;
    if (!h) {
        mapwidth = 0;
        mapheight = 0;
        return;
    }
    if (world->megatiled)
        return;
    mapOffset[0] = h->x;
    mapOffset[1] = h->y;
    mapwidth = h->width;
    mapheight = h->height;
    Tile *from = h->tiles;
    for (int i = 0; i < mapheight; i++) {
        memcpy(maptiles[i], from, h->width * 2);
        from += h->width;
    }
    for (int i = 0; i < mapheight; i++) {
        for (int j = 0; j < mapwidth; j++) {
        }
    }
}
