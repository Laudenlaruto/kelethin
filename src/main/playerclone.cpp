// Player::clone (main/Player), on its own: the copy constructor of the compiler, which needs all members with their types.
#include "gameobject.h"
#include "creature.h"
#include "player.h"

GameObject *Player::clone() { return new (blockAlloc(sizeof(Player))) Player(*this); }
