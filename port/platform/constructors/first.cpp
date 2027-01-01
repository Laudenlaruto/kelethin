// Linked in front of everything else: the constructors of the game's global objects calculate, too (the definitions of particles), so they run with the PS2's arithmetic. See last.cpp.
#include "../platform.h"

#include <new>

alignas(PS2Numbers) char numbersOfConstructors[sizeof(PS2Numbers)];
__attribute__((constructor)) static void begin() { new (numbersOfConstructors) PS2Numbers; }
