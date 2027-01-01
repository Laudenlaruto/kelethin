#pragma once
extern "C" {
void startLevels();                             // heap, pools, disc
// Reads LEVEL.GOB and sets its world up like gameLoadWorld does; the block of the world, its size and what worldInitWorld returned
unsigned char *setUpWorld(const char *level, const char *entrance, int memory, int *size, int *result, unsigned random);
const char *levelInTable(int number);           // "goblin1_f0": the levels the game knows, some with an entrance; 0 behind the last
unsigned worldRandom();
unsigned char *generated(int *size);             // the block that the generator of random levels made, or 0
void dropWorld();
int levelMemory(int number);                    // how much memory the textures of a random level may take
}
extern char *gameMemory;
