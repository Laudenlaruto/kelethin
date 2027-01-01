#pragma once
#include "../reference/start.h"
extern "C" {
// The texts of the disc, by number: the name of one, or 0 where there is none; and the text itself
const char *nameOfText(int number);
const unsigned short *textOf(const char *name);
// The text put together with an argument for every conversion: numbers from `first` on for %d and %f, 'A' for %c, `word` for %s, `wide` for %u
void together(unsigned short *out, const char *name, int first, const char *word, const unsigned short *wide);
// What the game says about a skill (0 to 62) at a rank; its class as typeid names it, 0 without a skill
const char *skillText(unsigned short *out, int skill, int rank);
// The title of the screens for the memory card
void cardTitle(unsigned short *out, int port, int slot);
}
