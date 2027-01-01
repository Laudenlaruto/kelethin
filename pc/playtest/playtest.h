#pragma once
#include "../reference/start.h"
#include <stdint.h>
struct PadBytes { uint16_t buttons; uint8_t leftX, leftY, rightX, rightY, pressure0, pressure1; };     // as the controller sends them (padUnprocessedData)
struct CreatureSeen {           // what a creature has besides
    float hitPoints, damageTaken;
    int state, stateTimer, slots;
    float position[8], weight[8];       // of its animations
};
extern "C" {
void newGame(const char *level, int race, unsigned random, int draws = 0);     // "goblin1_f0"; draws: see startGame
void gameFrame(const PadBytes *pad);
// One frame with everything that draws, as gameLoop() does it; the lists are handed over when the next one starts (platform/drawing.h)
void drawnFrame(const PadBytes *pad);
void beginDrawnFrame();
// The records of the finished frame in their order; 0 behind the last one
struct RecordSeen { unsigned tag, flags, texture; int list; };
int seeRecord(int number, RecordSeen *r);
struct DrawState { unsigned listBytes; int texturesLoading; unsigned short texturePlace; unsigned random, syncRandom, asyncRandom, pages, alwaysLoaded; };      // pages: where the memory for the textures of the level is
void seeDrawing(DrawState *s);
int seeCreature(void *object, CreatureSeen *c);                 // 0: it is none
// Where the player goes to fight: beside the nearest living enemy that was not `last` (0: there is none)
struct Spot { float x, y, z, hp; short heading; };
int nextFight(Spot *s, unsigned number);
void movePlayer(const Spot *s);
// A level that nobody plays, behind the start screen: comes back when endShownLevel() was called
void showLevel(const char *name);
void onlyLevel();                // before each of its pictures: without all that speaks to a player
bool flight(long n, int steps, float *at);      // for collecting textures: places over the whole level, one after the other
void flightSize(int *cells, long *bytes);
bool ofTheGround(const void *texture);
void endShownLevel();
struct FlameSeen { float x, y, depth; bool lamp; const void *object; };        // where a torch or a paper lantern stands in the picture (0 to 1 of a picture of 4:3, from the upper left corner)
int seeFlames(FlameSeen *to, int most);
const unsigned char *playerRecord(int *size);           // player[0], which lies in memory as on the PS2
}
