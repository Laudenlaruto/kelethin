// Megatile world map (unit main/MegatileInst).
#pragma once

#include "megatile.h"

class MGGlobals;

struct MegatileInst {
    FILE_POINTER(char) name;            // 0x00: (both are file offsets until megatileInstInit relocates them)
    FILE_POINTER(Megatile) tile;        // 0x04
    unsigned char orient;               // 0x08: quarter turns

    int getExitCount() const;
    int getSolidity(int x, int y) const;
    int getWidth() const;
    int getHeight() const;
    int getExitXpos(int i) const;
    int getExitYpos(int i) const;
    int getExitZpos(int i) const;
    int getExitDir(int i) const;
    int getExitShift(int i) const;
    int getEdgeflag(int rot, int x, int y) const;
    float calcCurvi(int a, int b) const;
    float dist(int a, int b) const;
    void displayExits() const;
    void displaySolidity() const;
    void displayEdging() const;
};

// One placed megatile instance (28900 bytes: sizeof makes MGWorldmap::getid's divide a multiply by 0x241B1209).
struct MGInst {
    struct Entry {
        int state;                      // 0 until the entry has been run, 3 when it spawned `child`
        MGInst *child;
    };

    MegatileInst *mega;                 // 0x0000
    int x;                              // 0x0004
    int y;                              // 0x0008
    int a;                              // 0x000C
    int b;                              // 0x0010
    float weight;                       // 0x0014
    int c;                              // 0x0018
    int selected;                     // 0x001C: entry to try first, -1 for none
    MGInst *owner;                      // 0x0020
    Entry entries[8];                   // 0x0024

    // The exits that could still be taken, each with a weight.
    struct Exits {
        struct Possible {
            int a, b, c, d, f;          // 0x00
            float weight;               // 0x14
            MegatileInst *mega;         // 0x18
        } e[128];
        int count;                      // 0xE00
        int b;                          // 0xE04
        float weight;                   // 0xE08
        float total;                    // 0xE0C: the weights' sum

        void addPossible(MegatileInst *m, int a, int b, int c, int d, int f, float weight);
        int pickRandom();
    };

    Exits exits[8];                     // 0x0064: the exits still to try for each entry

    int init(MGGlobals *g);
    void cycle(MGGlobals *g);
    int doEntry(int i, MGGlobals *g);
    void destroy(MGGlobals *g);
    void childKilled(MGInst *child, MGGlobals *g);
};

// The map of placed megatiles: a 32x32 window of cell ids and of edge flags (two layers) over the area x0..x1, y0..y1;
// outside it spanTo moves the window.
class MGWorldmap {
public:
    ptrint cell[32][32];                // 0x0000
    unsigned char edge[2][32][32];      // 0x1000
    int x0;                             // 0x1800
    int x1;                             // 0x1804
    int y0;                             // 0x1808
    int y1;                             // 0x180C
    ptrint dummy;                       // 0x1810: what get returns when the cell can't be had
    unsigned char edgeDummy;            // 0x1814: the same for getEdge
    char pad1815[3];
    MGInst *insts;                      // 0x1818

    void init();
    int spanTo(int x, int y);
    ptrint *get(int x, int y);
    unsigned char *getEdge(int layer, int x, int y);
    unsigned char getEdgeSafe(int layer, int x, int y) const;
    int getid(MGInst *inst);
    void place(MegatileInst *m, int x, int y, MGInst *inst);
    void remove(MegatileInst *m, int x, int y);
    int test(int x, int y, MegatileInst *m);
};

// The megatile generator's state: the world map followed by its 32 instance slots.
class MGGlobals : public MGWorldmap {
public:
    MGInst inst[32];                    // 0x181C
    char used[32];                      // 0xE349C: slots allocated
    char active[32];                    // 0xE34BC: slots in use
    int pad_E34DC;                      // 0xE34DC
    int jmp[0x34];                      // 0xE34E0: jmp_buf (the generator bails out through it when it runs out of slots)

    MGInst *createNewInstance(MegatileInst *m, int x, int y, int a, int b, float weight, int c, int selected, MGInst *owner);
    void init();
    void cycle();
    void activate(MGInst *i);
    void deactivate(MGInst *i);
    void removeInstance(MGInst *i);
};
