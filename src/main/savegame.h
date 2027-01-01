// What lies on the memory card and in the RAM slot (ramSlot, 0xB29C8 bytes: one saved game).
#ifndef SAVEGAME_H
#define SAVEGAME_H

#include "saveslot.h"
#include "sdk.h"

// An entry of the card's directory as asyncLoadGame and asyncSaveGame know it: retail copies it in doublewords there, and with unaligned loads in
// generateSortedListAndInfoHeaders, so its alignment was not the same everywhere.
struct AlignedDirEntry : sceMcTblGetDir {
} __attribute__((aligned(8)));

struct GameState {              // a script variable
    char name[0x20];
    char value[4];              // an int; as bytes, because the save holds it at any address
};

#endif
