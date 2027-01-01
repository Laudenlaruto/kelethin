// The original game in the interpreter (port/ee), started as far as a level can be loaded: the counterpart of startGame().
#pragma once
#include "../ee/ee.h"
#include <functional>
#include <map>
#include <string>
#include <vector>

struct Original {
    EE ee;
    std::string step;                           // the function that ran last, for a message
    uint64_t total = 0;                         // instructions so far

    explicit Original(const char *elf);
    uint32_t need(const char *name) const;      // the address of a function or variable; ends the program when there is none
    // Calls a function; does nothing after an error.
    void call(const char *name, const std::vector<uint64_t> &in, const std::vector<float> &floats = {});
    void lump(const char *name);
    uint32_t text(const char *t, int place = 0);        // puts a text (up to 79 characters) into free memory, one of four places
    void start();
    // A new game in a level ("goblin1_f0"), up to the first frame; the counterpart of newGame() in playtest
    void newGame(const std::string &level, int race, unsigned random);
    void movePlayer(float x, float y, float z, float hitPoints, short heading);
    void play(const void *padBytes);            // one frame of it, without what draws
    // With this set before start() the game draws, too: its texture memory is where it really is, and the thread that unpacks textures runs
    bool draws = false;
    void draw();                                // after a step: the frame's drawing list
    // What the game sends to its drawing hardware (with `draws`): a chain to channel 1 (VIF1) or 2 (GIF), or `quadwords` of data; and the moment when its finished list is to be drawn
    std::function<void(int channel, uint32_t address, int quadwords)> send;
    std::function<void()> list;
    static const uint32_t LIST = 0x3EC0000;     // where a list goes that nobody draws
    uint32_t &word(const char *name) { return ee.at<uint32_t>(need(name)); }
    // Every object of the grid, in the grid's order: where it is
    std::vector<uint32_t> objects();
    std::string line(uint32_t object);          // like objectLine, with the tags behind it

private:
    unsigned stream = 0;                        // the sector where the disc's stream goes on
    int semas = 0, threads = 1;
    std::map<int, uint32_t> entries;            // of the threads: where they begin, and their stacks
    std::map<int, uint32_t> stacks;
    std::map<int, EE::Thread> running;
    bool card = false;
    uint32_t iop = 0x2010000, library = 0x3E30000;        // the C library's own heap: what it needs to read numbers with a point
    std::map<uint32_t, std::string> types;
};

std::string objectLine(const char *type, const char *name, const float *pos, float radius, float height, int flags, short heading, unsigned seed, int c28, int c29);
