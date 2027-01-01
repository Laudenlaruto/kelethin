// The game's own data, read from the player's copy of the PS2 executable (see README.md). The project holds only where it is and what it is made of.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace data {

// Fills every variable of tables.inc from the executable. Call it before any code of the game runs. False: `problems` says why.
bool load(const char *executable);
bool load(const std::vector<unsigned char> &executable);        // its bytes, from the disc

// Turns the variables back into the PS2's form and compares them with the executable. Returns the number of tables that differ.
struct Result {
    int tables, elements, pointers, strings, different;
    long bytes;
};
Result check();

// Where a variable of the executable lives here (also inside an array), or null.
void *find(uint32_t address);

// Gives the address of a function of the game for a table; by default there is none, and the pointer stays null and is counted.
extern void *(*function)(uint32_t address, const char *oldName, const char *name);

extern std::vector<std::string> problems;
extern int functionsWithoutCode;

}  // namespace data
