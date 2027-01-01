// Linked behind everything else: the end of what first.cpp begins
#include "../platform.h"

extern char numbersOfConstructors[];
__attribute__((constructor)) static void end() { reinterpret_cast<PS2Numbers *>(numbersOfConstructors)->~PS2Numbers(); }

// See middle.cpp
char gameEndsWithValue[16] = {1}, gameEnds[16];
static char inside[16];
char *gameEndsInside() { return inside; }
