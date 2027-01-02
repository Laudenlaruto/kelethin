// The character editor: five pages of the program's menu over the running game. It changes the character that is being played, with the game's own functions; the game's own save keeps it.
#pragma once

bool gameIsFree();              // no menu, dialog, scene or loading of the game itself
void gameText(char *to, int room, const unsigned short *from);      // the game's letters as UTF-8
bool characterOpens(int player);        // the menu opens, for this player if he can be changed, else for the first who can; false: for nobody
static const char *const classNames[] = {"Barbarian Warrior", "High Elf Cleric", "Dark Elf Shadow Knight", "Wood Elf Ranger", "Erudite Wizard"};
void characterSave();           // the whole game, as at a pillar; then characterSaves() gets it
void characterSaves(const char *slot, int size);        // (main.cpp)
struct CharacterRow { char name[64], value[128], about[400]; };
// The rows of page 0 (character), 1 (skills) , 2 (equipment), 3 (magic powers) or 4 (potions and gems); 0: nobody can be changed now
int characterRows(int page, CharacterRow *rows, int most);
// by: -1 or 1 for left and right, 0 for the button. Happens in the game's next step
void characterChange(int page, int row, int by);
bool characterBalance();        // health and mana of everybody anew, after the setting "Balance" changed; false: not possible now
