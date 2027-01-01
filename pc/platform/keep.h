// The whole state of the game, kept and brought back: the start screen has the game show a level, and afterwards the game begins as if that had never been.
#pragma once
// Only from the main thread, between two things the game does (not while a texture is being unpacked: false then, and nothing is kept).
bool keepGame();
// Everything as it was at keepGame(); what was kept is given back. How many numbers of 8 bytes are others all the same (the thread that unpacks textures has begun anew, time has passed)
int returnGame();

// The same for what the files of this folder have for the game: true keeps it, false brings it back
void keepHost(bool keep);
void keepSound(bool keep);
void keepSystem(bool keep);
void keepCard(bool keep);
