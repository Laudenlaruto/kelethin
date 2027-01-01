// Compares the running game with the original in the interpreter: every object with all its members, the player's record, the random numbers.
#pragma once
#include "../reference/fields.h"
#include "../reference/original.h"

#include <map>
#include <string>
#include <vector>

struct Comparison {
    Original &ps2;
    const char *level;                          // for the messages
    Fields fields;
    std::map<std::string, int> unknown;         // kinds of objects without a list of members
    int creatures = 0, hits = 0, deaths = 0, playerHits = 0, made = 0;      // what happened, to see that a test tests something
    std::vector<std::string> here;              // the objects, a line for each

    Comparison(Original &o, const char *l) : ps2(o), level(l) {}
    int differences(unsigned frame);            // how many there are now; the first ones are printed

    int seedOf(const void *object) const;       // where the PS2 has an object that is here at this place

private:
    std::map<const void *, uint32_t> address;
    std::vector<const void *> objects;
    std::vector<std::string> kinds;
    std::map<uint32_t, float> health;           // of the creatures, by where they are on the PS2
    size_t before = 0;
};
