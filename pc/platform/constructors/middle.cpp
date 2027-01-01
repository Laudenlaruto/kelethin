// Linked between the port's own files and the game's: from these variables on, up to those in last.cpp, all memory is the game's (keep.cpp).
// One of each kind, since the linker keeps what has a value, what has none, and what only one file sees apart.
char gameBeginsWithValue[16] = {1}, gameBegins[16];
static char inside[16];
char *gameBeginsInside() { return inside; }
