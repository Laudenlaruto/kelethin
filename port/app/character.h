// The character editor: five pages of the program's menu over the running game. It changes the character that is being played, with the game's own functions; the game's own save keeps it.
#pragma once

void characterOpens();          // the menu opens: the first player who can be changed
struct CharacterRow { char name[64], value[128], about[400]; };
// The rows of page 0 (character), 1 (skills) , 2 (equipment), 3 (magic powers) or 4 (potions); 0: nobody can be changed now
int characterRows(int page, CharacterRow *rows, int most);
// by: -1 or 1 for left and right, 0 for the button. Happens in the game's next step
void characterChange(int page, int row, int by);
