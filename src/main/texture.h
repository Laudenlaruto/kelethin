// A loaded texture, as far as the code decompiled so far reads it (the other files still carry partial local copies).
#ifndef TEXTURE_H
#define TEXTURE_H

#include "../ptrint.h"

struct _drawRecord;

// Makes the offset `p` in a loaded file a pointer, of whatever type T.
#ifndef FAYDARK_PC
#define RELOCATE(T, p, base) ((p) = (T *)((char *)(p) + (int)(base)))
#else
#define RELOCATE(T, p, base) FILE_RELOCATE(p, base)
#endif

struct _texture {
    short width;                    // 0x00
    short height;                   // 0x02
    unsigned short blockSize;       // 0x04: drawAddToList drops textures whose size is not below textureMaxBlockSize
    short size6;                    // 0x06: size of the texture data in 128-byte units (textureInitTexture)
    short flags;                    // 0x08: 1 = one block, 0x100 = a table of blocks
    short f0A;                      // 0x0A
#ifdef TEXTURE_WIDTH
    unsigned int bufferWidth;       // 0x0C: the GS's buffer width and format (TEX0 from bit 14 on)
#else
    char pad0C[4];
#endif
    FILE_POINTER(char) tableAt;     // 0x10: an offset from the texture until textureInitTexture, then the address of the table
    FILE_POINTER(char) data;        // 0x14
    short flag18;                   // 0x18
    short cacheIndex;               // 0x1A
    int drawFrame;                  // 0x1C: drawFrameNm when the lists below were last reset
    FILE_POINTER(_drawRecord) drawn[8]; // 0x20: the last record added to each of the eight lists for this texture
};

// Where a texture page of the level lives in the level's .tex file (8 bytes).
struct TexPageInfo {
    int offset;                     // 0x00: in the file
    int size;                       // 0x04
};

// A door of the level (0x1C bytes): a run of entries of the world's second table plus one polyset.
struct WorldDoor {
    int first;                      // 0x00: index of its first entry in _worldHeader::entries
    short count;                    // 0x04: entries it owns
    short flags;                    // 0x06: bit 0 = taken (kept active)
    int x, y, z;                    // 0x08: where it sits, in quarter units
    short cosine, sine;             // 0x14: its angle (scaled by D_00480000)
    short polyset;                // 0x18: index into _worldHeader::polysets
    char pad1A[2];
};

// The grid of heights under a polyset: samples in 1/16 units, row by row.
struct HeightMap {
    int x0, y0;                     // 0x00: origin of the grid
    int width, height;              // 0x08
    short minH, maxH;               // 0x10: lowest and highest sample (before the polyset's own height)
    short samples[1];               // 0x14
};

// A polyset of the world (0x24 bytes), as far as the doors touch it.
struct collisionPart {
    short minX, minY;               // 0x00: its box on the collision grid
    short maxX, maxY;               // 0x04
    int frame;                      // 0x08: collisionFrame when the part was last listed
    FILE_POINTER(HeightMap) map;    // 0x0C
    unsigned short flags;           // 0x10: bit 0 = mirrored, bit 1 = collision off
    char pad12[0x14 - 0x12];
    int posX, posY;                 // 0x14: where it sits, in quarter units
    int height;                     // 0x1C: a door's height (worldSetDoorHeight)
    short cosine, sine;             // 0x20: its angle (scaled by D_00480000)
};
typedef collisionPart WorldPolyset;

// An entry of the world's second table (0x3C bytes).
struct WaterPatch;

// What an entry with bit 7 set points at: a water polyset.
struct WorldEntryData {
    int f00;
    int f04;
    FILE_POINTER(WaterPatch) patch; // 0x08: its water patch, which points back at it
    char pad0C[0x04];
    char waterBits[0x80];           // 0x10: set to 0xFF when the water is set up
};

struct WorldEntry {
    FILE_POINTER(WorldEntryData) data; // 0x00: only when bit 7 of flags is set
    int f04;                        // 0x04: cleared by worldReset when bit 11 of flags is set
    float minX, minY, minZ;         // 0x08: bounding box
    float maxX, maxY, maxZ;         // 0x14
    int textureOffset;              // 0x20: offset of the texture in its page
    int flags;                      // 0x24: bit 7 = water, bit 8 = flash
    int doorX, doorY, doorZ;        // 0x28: where a door's entry sits once the door is moved
    short page;                     // 0x34: texture page, or 0
#ifdef WORLD_DOOR_ANGLE_UNION          // set by worldinitworld.cpp: seen by the others, it changes four matched functions of the inventory and shop files
    union {                         // 0x36: the door's angle, set by worldMoveDoor. A union: retail reads every pointer again after a
        struct {                    // store to it (worldMoveDoor, worldReset), which GCC does not do for a plain short
            short doorCos, doorSin;
        };
        short doorAngle[2];
    };
#else
    short doorCos, doorSin;         // 0x36: the door's angle, set by worldMoveDoor
#endif
    char pad3A[2];
};

struct MegatileRoot;

// The world, as far as the texture and door code read it.
struct _worldHeader {
    int numEntries;                 // 0x00: entries in the second table
    FILE_POINTER(short) tree;       // 0x04: root of the tree of polyset boxes, a stream of halfwords
    int gridX;                      // 0x08: origin of the collision grid, in cells
    int gridY;                      // 0x0C
    int gridW;                      // 0x10: cells per row
    int gridH;                      // 0x14: rows
    FILE_POINTER(FILE_POINTER(short)) gridCells; // 0x18: one list of polyset numbers (ended by -1) per cell
    int numPolysets;                // 0x1C
    FILE_POINTER(WorldPolyset) polysets; // 0x20
    FILE_POINTER(WorldEntry) entries; // 0x24
    int pathX;                      // 0x28: origin of the route grid, in cells
    int pathY;                      // 0x2C
    int pathWidth;                  // 0x30: cells per row
    int pathHeight;                 // 0x34: rows of the route grid
    FILE_POINTER(int) pathCells;   // 0x38: one int per cell, the low 16 bits are flags, the high 16 the number of users
    char pad03C[0x4C - 0x3C];
    FILE_POINTER(void) f4C;         // 0x4C: an offset until worldInitWorld, then the address
    int numDoors;                  // 0x50
    FILE_POINTER(WorldDoor) doors;  // 0x54
    int firstPage;                  // 0x58: the number of the first texture page
    int lastPage;                   // 0x5C: the number of the last texture page
    int segmentBlocks;              // 0x60: non-zero for a level with a segment cache; then the blocks of the largest 3x3 grid area
    FILE_POINTER(TexPageInfo) pages; // 0x64: one entry per page from firstPage on
    float segmentSize;          // 0x68: the edge of a cell of the texture grid, 960.0 when the file leaves it 0
    FILE_POINTER(_texture) mapTexture; // 0x6C: the pictures of the automap; 0 for a level without a map
    FILE_POINTER(MegatileRoot) megatiled; // 0x70: non-zero for a world built from megatiles (random levels)
    int flags;                      // 0x74: bit 0 = the texture grid is in units of four cells
    int cellListBase;           // 0x78: added to the grid's cell lists when they are made absolute
    FILE_POINTER(void) segmentCache; // 0x7C: memory for the texture pages round the camera ("segment cache")
    FILE_POINTER(void) mapTiles; // 0x80: the automap's tiles (MapHeader; for megatiles their pictures): an offset until worldInitWorld, then the address
};

extern char texturePageTable[0x9C40];   // slot in texturePageLoc of each texture page, or -1
#ifdef FAYDARK_PC
// A picture that is wider, or a camera that stands further away, sees more of the ground than nine pages: forty-nine, in tables of their own (main/texprocessload.cpp)
enum { LEVEL_PAGES = 49, PAGE_SLOTS = LEVEL_PAGES + 8 };
#define texturePageLoc nearPageLoc
#define texturePageSegLoc nearPageSegLoc
#define texturePageBlock nearPageBlock
#define loadKillList nearKillList
#else
enum { LEVEL_PAGES = 9, PAGE_SLOTS = 17 };
#endif
extern char *texturePageLoc[PAGE_SLOTS];        // where each loaded page lives; the first slots belong to the level's own pages, the last eight to those that are always there
void texClearAlwaysLoadedPages();

struct AlwaysLoadedPage {
    int page;                       // 0x00: texture page number
    char *data;                     // 0x04: where it was loaded
};

// One 4 KB page of the decompression buffer: the texture living in it and the next page of that texture (8 bytes).
#ifdef FAYDARK_PC
// Room for what is unpacked, in pieces of 4 KB. What is seen at once has to fit, and that is more than on the PS2: what finds no room is not drawn, however long one waits
enum { UNPACKED_PAGES = 0x2000 };
#define uncompMap largeUncompMap            // (main/cacheclear.cpp)
#else
enum { UNPACKED_PAGES = 0x500 };
#endif
struct UncompEntry {
    _texture *owner;                // 0x00
    UncompEntry *next;              // 0x04
};

// One slot of the ring of textures held in the cache (12 bytes).
struct TexCacheEntry {
    _texture *tex;                  // 0x00
    short f04;                      // 0x04
    short f06;                      // 0x06
    short refs;                     // 0x08
    char pad0A[2];
};

#endif
