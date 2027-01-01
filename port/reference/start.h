#pragma once
struct ObjectSeen {             // what every object has
    const char *type, *name;
    char **tags;
    const float *pos;
    float radius, height;
    int flags;
    short heading;
    unsigned seed;
    char c28, c29;
    void *object;
};
extern "C" {
const char *levelInTable(int number);           // "goblin1_f0": the levels the game knows, some with an entrance; 0 behind the last
void startGame(int draws = 0);             // draws: with what drawing needs
void visitObjects(void (*tell)(const ObjectSeen *));
void randomStates(unsigned *a, unsigned *b);
}
