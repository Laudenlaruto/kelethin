// What the program's files share: main.cpp (the window, the start screen, the game), pads.cpp (controllers and keyboard), testing.cpp (what only tests use)
#pragma once
#include "../render/gpu.h"

#include <SDL3/SDL.h>

#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace app {
// Everything the game calls runs with the PS2's arithmetic; what belongs to this machine should not.
struct Own {
    uint64_t before;
    Own()
    {
#if defined(__aarch64__)
        __asm__ volatile("mrs %0, fpcr" : "=r"(before));
        __asm__ volatile("msr fpcr, %0" : : "r"(uint64_t(0)));
#elif defined(__x86_64__)
        before = __builtin_ia32_stmxcsr();
        __builtin_ia32_ldmxcsr(0x1F80);
#endif
    }
    ~Own()
    {
#if defined(__aarch64__)
        __asm__ volatile("msr fpcr, %0" : : "r"(before));
#elif defined(__x86_64__)
        __builtin_ia32_ldmxcsr(unsigned(before));
#endif
    }
};

enum : unsigned { L2 = 1, R2 = 2, L1 = 4, R1 = 8, TRIANGLE = 0x10, CIRCLE = 0x20, CROSS = 0x40, SQUARE = 0x80, SELECT = 0x100, L3 = 0x200, R3 = 0x400, START = 0x800, UP = 0x1000, RIGHT = 0x2000, DOWN = 0x4000, LEFT = 0x8000 };
enum : unsigned { WALK_UP = 1 << 16, WALK_DOWN = 1 << 17, WALK_LEFT = 1 << 18, WALK_RIGHT = 1 << 19 };       // the left stick, in tests

// ---------------------------------------------------------------- main.cpp
extern std::unique_ptr<render::Gpu> gpu;
extern long pictures, lastPicture;          // shown so far; --frames
extern std::string shot;                    // --shot, --also
extern std::vector<long> also;
extern bool fast, hidden;                   // --fast, --hidden
// The start screen, and the level that the game shows behind it
struct Title {
    bool on = false;                        // from the first picture until the game begins
    enum { NOT_YET, LOADS, SHOWN, OVER } level = NOT_YET;
    bool plays = false;                     // Play was chosen, at this time:
    double from = 0;
    float dark = 0, town = 0, loud = 0;     // 0 to 1: how far the scene has faded out; the level has come out of the mist; its sound can be heard
    bool covered = false;
    bool canLeave = false;                  // the game is at the level, and may be left with a jump
    int ready = 0;                          // pictures in a row with all textures
    double levelFrom = 0, last = -1;
    long turns = 0;
};
extern Title title;
void save(const std::string &shot);
[[noreturn]] void leave(int code);
inline double seconds() { return double(SDL_GetTicksNS()) * 1e-9; }
// What may help when something does not work: log.txt beside the settings
extern FILE *noted;
template <class... T> void note(const char *format, T... what)
{
    if (!noted)
        return;
    fprintf(noted, "%8.2f  ", double(SDL_GetTicksNS()) * 1e-9);
    fprintf(noted, format, what...);
    fputc('\n', noted), fflush(noted);
}


// ---------------------------------------------------------------- pads.cpp
extern unsigned blocked[4];                 // held since the menu was closed
extern unsigned shortcuts;                  // pressed while Select was held: TRIANGLE the warp menu, START the settings
void sitAll();                              // the controllers that are there
void sit(SDL_JoystickID id);                // one was connected
void stand(SDL_JoystickID id);              // one is gone
void seatKeys();                            // where the keyboard plays, as the settings have it
bool besideKeys(SDL_JoystickID id);          // does this controller play for the one who has the keyboard and the buttons on the screen?
void keysAreUsed();                         // whoever lost the controller beside the keyboard plays on with that
unsigned held(float (&stick)[2]);           // by anybody, for the program's own menu; stick: the left ones
int padNames(std::string &all);             // what is connected, for the first page; how many
bool pad(int player, uint8_t *data);        // for the game: Host::pad and Host::rumble
void rumble(int player, int small, int big);

// ---------------------------------------------------------------- meter.cpp; all but the first only while nobody else draws
void meterSlept(double time);               // the game had nothing to do
void meterShown(int each);                  // a picture was shown, one of so many for each of the game's
void meterTurn(int width, int height, double waits);    // a picture of the game is through; the size of the window, and how long it waited for the graphics

// ---------------------------------------------------------------- testing.cpp
extern long titleUntil;                     // TITLE_UNTIL: plays at that picture, and the pictures and --press count from the game's first one on
extern unsigned randomSeed;                 // --random: somebody who tries everything
extern long tour, besidePicture;            // --tour, --beside
extern char beside[64];
void parsePresses(const char *text);        // --press
bool pretends();                            // are there controllers that only this test has?
void pretend();                             // connects them and presses their buttons
unsigned testButtons(int player, bool keys, float *axes);       // what a test holds down; keys: this player has the keyboard
void testLate();                            // before a picture of the game is shown
void testPicture();                         // after it: counts, saves, moves the player, ends
void testViews();                           // other views than the player's
std::string entrance(const std::string &level);
}
