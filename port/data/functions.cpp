// The functions that the game's tables point to, for a program that has all of the game's code.
#include "functions.h"

#ifdef __APPLE__
#define PREFIX "_"
#else
#define PREFIX ""
#endif
#define FUNCTION(address, old, name) extern "C" char code_##address[] __asm__(PREFIX name);
#include "tables.inc"
#undef FUNCTION

void *gameFunction(uint32_t address, const char *, const char *)
{
    switch (address) {
#define FUNCTION(address, old, name) case address: return code_##address;
#include "tables.inc"
    }
    return nullptr;
}
