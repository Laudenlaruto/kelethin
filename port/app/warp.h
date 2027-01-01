// The warp menu: a page for each act with its places. It uses the game's own change of level, as the game's hidden warp menu did.
#pragma once

struct CharacterRow;
int warpAct();                  // where the players are, from 0
int warpRows(int act, CharacterRow *rows, int most);       // 0: there is no such act, or nobody can go anywhere now
// by: -1 or 1 another part of a dungeon, 0 go there: in the game's next step; true when somebody goes
bool warpChange(int act, int row, int by);
