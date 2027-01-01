#pragma once
extern "C" {
void startGame();                                   // heap, pools, disc
int fileSize(const char *name);                     // -1 if it is not there
unsigned char *loadFile(const char *name, int size, int offset);        // with the game's own code
void freeFile(unsigned char *data);
int fileCount(int layer);
const char *fileName(int layer, int number);
struct LumpPart { const char *name; int offset, size; };
int loadLump(const char *name, LumpPart *parts, int most);      // the number of its parts
int heapFree();
int heapBlocks();                                   // 1: everything has been given back
void *take(int size);
void give(void *);
int poolTest();                                     // the pools of objects; 0: all right
}
