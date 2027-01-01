#include "saves.h"
#include "character.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <sys/stat.h>
#include <unistd.h>

namespace files = std::filesystem;

// src/main/savegame.h and playergold.h: the first player's record, and what is where in it
const long SIZE = 0xB29C8, PLAYER = 0x132E, RECORD = 0x5DB0, PLAYERS = 0x6A, CLASS = 0x50, LEVEL = 0x59;

std::vector<SavedGame> savedGames(const std::string &folder)
{
    std::vector<SavedGame> all;
    std::error_code bad;
    for (const auto &f : files::directory_iterator(folder + "/BASLUS-20565", bad)) {
        const std::string file = f.path().string(), n = f.path().filename().string();
        struct stat s = {};
        if (n[0] == '.' || n.find("_slot") == std::string::npos || stat(file.c_str(), &s) || s.st_size < SIZE)
            continue;
        uint8_t head[PLAYERS + 2], player[RECORD];
        FILE *in = fopen(file.c_str(), "rb");
        const bool read = in && fread(head, 1, sizeof head, in) == sizeof head && !fseek(in, PLAYER, SEEK_SET) && fread(player, 1, sizeof player, in) == sizeof player;
        if (in)
            fclose(in);
        if (read && !strncmp((const char *)head, "gameComplete", 12))        // the story is over: the game does not load these either
            continue;
        if (!read || player[0xA8] != 0xAA || player[0xE7] != 0xAA || player[CLASS] > 4)         // two marks that playerInit() leaves
            continue;
        SavedGame g = {file, std::string((const char *)player, strnlen((const char *)player, 32)), "", head[PLAYERS], (long long)s.st_mtime};
        if (g.players > 1)
            g.name += " and " + std::to_string(g.players - 1) + " more";
        char when[64];
        const time_t t = s.st_mtime;
        strftime(when, sizeof when, "%d.%m.%Y, %H:%M", localtime(&t));
        g.about = std::string(classNames[player[CLASS]]) + ", level " + std::to_string(player[LEVEL]) + " (" + when + ")";
        all.push_back(g);
    }
    std::sort(all.begin(), all.end(), [](const SavedGame &a, const SavedGame &b) { return a.when > b.when; });
    all.resize(std::min<size_t>(all.size(), 20));         // more would be too small to read
    return all;
}

bool readSavedGame(const std::string &file, char *to, int size)
{
    FILE *in = fopen(file.c_str(), "rb");
    const bool good = in && fread(to, 1, size_t(size), in) == size_t(size);
    if (in)
        fclose(in);
    return good;
}

bool writeSavedGame(const std::string &file, const char *from, int size)
{
    const files::path to = file, part = to.parent_path() / ("." + to.filename().string() + ".part");
    const files::path old = to.parent_path().parent_path().parent_path() / "before editing";      // <memory card>/BASLUS-20565/<file>
    std::error_code bad;
    files::create_directories(old, bad);
    char when[32];
    const time_t t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());        // (time() is the game's)
    strftime(when, sizeof when, " %Y-%m-%d %H.%M.%S", localtime(&t));
    files::path copy = old / (to.filename().string() + when);
    for (int n = 2; files::exists(copy, bad); n++)           // never over another one: it may be the only good one
        copy = old / (to.filename().string() + when + " " + std::to_string(n));
    if (!files::copy_file(to, copy, bad))
        return false;
    FILE *out = fopen(part.c_str(), "wb");
    bool good = out && fwrite(from, 1, size_t(size), out) == size_t(size) && !fflush(out) && !fsync(fileno(out));
    good = out && !fclose(out) && good;
    if (good)
        files::rename(part, to, bad);
    if (!good || bad)
        return files::remove(part, bad), false;
    return true;
}
