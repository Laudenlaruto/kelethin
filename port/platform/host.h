// What a program that runs the whole game puts in the PS2's place: a screen that ticks, controllers, time. Without it (`on` is false: the tests) nothing takes time and nobody plays.
#pragma once
#include <cstdint>

struct Host {
    bool on = false;
    void (*blank)() = nullptr;                  // waits for the next vertical blank, 59.94 times a second; the place to look after the window
    bool (*pad)(int player, uint8_t *data) = nullptr;       // a controller's 32 bytes as scePadRead gives them; false: none is connected
    void (*rumble)(int player, int small, int big) = nullptr;       // 0 or 1; 0 to 255
    // The finished picture is to be shown: how much of it counts over the one before (128: all), and its colour (128: as it is). black: the display is off
    void (*show)(int fresh, int red, int green, int blue, bool black) = nullptr;
    double (*seconds)() = nullptr;              // time that passes
    double due = 0;                             // when the next picture is to be there, on that clock
    const char *saves = nullptr;                // the folder that stands for the memory card
    void (*loads)() = nullptr;                  // called many times a second while the game reads and unpacks, in place of its loading screen
};
extern Host host;
// Set by the program for tests: a level to begin in, without the menus
extern bool (*host_view)(float *eye, float *toward);       // another view than the player's: where from, and the direction (of length 1)
extern float host_camera;           // times the camera's distance
extern int host_balance;            // 1: the port's own (src/main/balance.h)
extern float host_wide;             // how much wider than 4:3 the picture is: what stands there has to be drawn
extern const char *host_level;
extern void (*host_title)();        // called once the game is set up, before its first logo
extern int host_players, host_race;
extern bool (*host_slot)(char *to, int size);       // gives the saved game to begin with (to 0: only tells); false: there is none

// Whether something (0 reading parts of the level, 1 unpacking textures) has not used up its time in this picture yet; never without a host
bool hostHasTime(int of, int thousandths);
bool hostOn();
void hostPicture();                 // a new one begins

// To be called now and then while the game loads: its loading screen moves on, or host.loads is called
void hostLoads();
void hostLeaves();                  // host.loads does not return: the game's functions are left with a jump
