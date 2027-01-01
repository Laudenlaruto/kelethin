// The saved games, as the start screen's character editor needs them
#pragma once
#include <string>
#include <vector>

struct SavedGame { std::string file, name, about; int players; long long when; };      // name: who plays in it
std::vector<SavedGame> savedGames(const std::string &folder);      // the newest first
bool readSavedGame(const std::string &file, char *to, int size);
// Puts it in the file's place once it is complete; the old one goes to the folder "before editing" beside the memory card
bool writeSavedGame(const std::string &file, const char *from, int size);
