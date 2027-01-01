// The game's disc: an image of it. Everything the game reads comes through here, so this is also where files of a mod can take the place of the disc's.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace disc {

const int SECTOR = 2048;

// Opens the image (sectors of 2048 bytes, one or two layers). False: `problem` says why.
bool open(const char *image);
extern int (*opener)(const char *image);      // gives the file; Android's have names that only its own functions know
extern std::string problem;

struct File {
    uint32_t sector, size;      // the sector counts from the start of the image
    bool directory;
};
// "\\BG\\DATA\\UI.LMP" or "BG/DATA/UI.LMP", on one layer or (-1) on the first that has it
bool find(const char *path, File &file, int layer = -1);
std::vector<std::string> list(const char *path, int layer);
bool read(uint32_t sector, uint32_t sectors, void *to);
std::vector<unsigned char> whole(const char *path);

}  // namespace disc
