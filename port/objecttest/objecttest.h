#pragma once
#include "../reference/start.h"
extern "C" {
void loadLevel(const char *level, const char *entrance, unsigned random);
// The pose of a creature: its animation goes on by `seconds`, then the matrices of its bones, 12 short numbers each; how many bones, 0 without an animation
int pose(void *object, float seconds, const short **rows);
}
