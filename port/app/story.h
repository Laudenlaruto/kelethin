// The story menu: a page for each act with what happens in it. Each line stands for some of the variables that the scripts of the levels keep.
#pragma once

struct CharacterRow;
int storyRows(int act, CharacterRow *rows, int most);      // 0: there is no such act, or the game is busy
void storyChange(int act, int row);     // done or not yet, in the game's next step
