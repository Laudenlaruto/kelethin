// The port as a program: a window, controllers and keyboard, and the game's own main() from its first logo on.
//   champions [image of the disc]        without one it takes the last one, or asks
//   --height N       lines of the picture that is drawn (default: the window's)
//   --rate 120       pictures a second (default: the display's; 60 is the original's). The game runs at 60 all the same, the others are drawn in between
//   --shape 16:9     shape of the picture (default: the window's, from 4:3 to 21:9; 4:3 is the original's)
//   --window WxH     size of the window; --full: the whole screen
//   --saves FOLDER   where the memory card is (default: in the user's own folder for programs)
//   --level NAME     goes into a level at once, without the menus
//   --players N, --race N    with --level: how many play, and as what (0 to 9)
//   For tests: --random N has somebody press everything (N: another one each time);
//   --time 0.5 shows what stands halfway between two pictures of the game;
//   --tour N goes through all levels of the story with the same players, N pictures each, from fight to fight, and nobody dies;
//   --beside "60 Savepoint" puts the player beside the first object of that kind at picture 60; --frames N ends after N pictures, --shot FILE.png saves the last one, --also 100,200 others (FILE-100.png), --press "60 cross, 90 start, 120 up 30" presses buttons (picture, button, for how many pictures), --fast does not wait, --hidden shows no window,
//   --sound FILE writes the sound (16 bits, two channels, 48 kHz, no header)
#include "../data/data.h"
#include "../data/functions.h"
#include "../graphics/frame.h"
#include "../platform/disc.h"
#include "../platform/drawing.h"
#include "../platform/host.h"
#include "../platform/keep.h"
#include "../platform/platform.h"
#include "../platform/sound.h"
#include "../playtest/playtest.h"
#include "../reference/start.h"
#include "../render/gpu.h"
#include "settings.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <csetjmp>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

extern char *gameMemory;
extern char coreLoadingScreenRunning;
int gameMain(int argc, char **argv);
struct ActLevel { char *name; int size; };
extern ActLevel *allActs[];
extern int actLevelCount[], actCount, cheatInvulnerability;
extern char levelName[], packetBuffer[];
void newLevel(char *name);
void memDumpHeap();
void scriptSetGameState(char *name, int value);
extern char hudNoDraw;
extern char interfaceOn, texturesAreLoading, texturesAreDecompressing;
extern volatile int decodeQHead, decodeQTail;
extern int frameNm, drawFrameNm, nmPlayers, gameDifficulty;
extern float worldDifficulty;
extern int gamePause;
extern unsigned short *playerSelectExitMessage;
int memBiggestFreeBlock(), memTotalAllocations();

namespace {
SDL_Window *window;
std::unique_ptr<render::Gpu> gpu;
// Who plays with what. A controller keeps its player: when it drops out, its seat waits for it, or for the next one that is connected, and nobody else moves.
struct Seat { SDL_Gamepad *pad = nullptr; SDL_GUID kind = {}; std::string serial; bool lost = false; };       // lost: its controller went away while it played
Seat seats[4];
int keysSeat = 0;                           // the keyboard's player; -1: four controllers are there, and it does not share
int lines = 0;                              // --height
int rate = 0;                               // --rate: pictures a second, 0: as many as the display shows
float timeOf = 1;                           // --time
float shape = 0;                            // --shape: width by height; 0: the window's
long pictures = 0, lastPicture = -1;
std::string shot;
std::vector<long> also;
bool fast = false;
FILE *recording = nullptr;
struct Press { long from, to; unsigned buttons; int pad; };      // pad: 1 to 4, a controller that only tests have; 0 the keyboard
enum { PLUG = 1 << 24, PULL = 1 << 25 };                        // that controller is connected, disconnected
long tour = 0;                              // --tour
long besidePicture = -1;                    // --beside
char beside[64];
unsigned short textNone[1];
bool randomPaused = false;
unsigned randomSeed = 0;                    // --random: somebody who tries everything
std::vector<Press> presses;
bool hidden = false;                        // --hidden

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
const std::map<std::string, unsigned> names = {{"l2", L2}, {"r2", R2}, {"l1", L1}, {"r1", R1}, {"triangle", TRIANGLE}, {"circle", CIRCLE}, {"cross", CROSS}, {"square", SQUARE}, {"select", SELECT},
                                               {"l3", L3}, {"r3", R3}, {"start", START}, {"up", UP}, {"right", RIGHT}, {"down", DOWN}, {"left", LEFT},
                                               {"walkup", 1u << 16}, {"walkdown", 1u << 17}, {"walkleft", 1u << 18}, {"walkright", 1u << 19}, {"plug", PLUG}, {"pull", PULL}};

// The pictures in between are shown by a thread of their own, each at its time, while the game is at the next one already.
struct Later {
    std::mutex mutex;                       // whoever draws or shows
    std::condition_variable woken;
    int each = 0, next = 1;                 // the next of so many; behind the last one: nothing to do
    double from = 0;
    render::Look look;
} later;
std::unique_lock<std::mutex> drawing()     // nobody else draws, and the last picture's others are through
{
    std::unique_lock<std::mutex> turn(later.mutex);
    later.woken.wait(turn, [] { return later.next > later.each; });
    return turn;
}

void save(const std::string &shot)
{
    const auto turn = drawing();
    const std::vector<uint8_t> p = gpu->screen(gpu->width(), gpu->height());
    if (!ps2::png(shot.c_str(), p, gpu->width(), gpu->height()))
        fprintf(stderr, "%s cannot be written\n", shot.c_str());
}

std::string attempt;                        // the file that says that the level behind the start screen is being tried
[[noreturn]] void leave(int code)
{
    if (!attempt.empty())
        remove(attempt.c_str());
    drawing().release();                    // for good
    gpu.reset();
    SDL_Quit();
    fflush(nullptr);
    _Exit(code);                            // the game never ends by itself, and its threads sleep for ever
}

int pictureLines(int h) { const int n = lines ? lines : chosenSettings.lines; return std::max(1, n > 1 ? n : n ? 2 * h : h); }
// As wide as the window, but not narrower than the original, and not wider than the game can draw
int pictureWidth(int w, int h, int height)
{
    const float s = shape > 0 ? shape : !chosenSettings.wide ? 4.0f / 3 : std::clamp(float(w) / float(std::max(h, 1)), 4.0f / 3, 2.4f);
    host_wide = s * 3 / 4;
    return std::max(1, int(std::lround(s * float(height))));
}
void pictureSize(int w, int h)
{
    const int height = pictureLines(h), width = pictureWidth(w, h, height);
    const auto turn = drawing();
    if (width != gpu->width() || height != gpu->height())
        gpu->resize(width, height);
}

// What may help when something does not work: log.txt beside the settings
FILE *noted = nullptr;
template <class... T> void note(const char *format, T... what)
{
    if (!noted)
        return;
    fprintf(noted, "%8.2f  ", double(SDL_GetTicksNS()) * 1e-9);
    fprintf(noted, format, what...);
    fputc('\n', noted), fflush(noted);
}

std::string chosen;
bool asked = false;
void picked(void *, const char *const *files, int)
{
    if (files && files[0])
        chosen = files[0];
    asked = true;
}

void sit(SDL_JoystickID id)                 // a controller that was connected
{
    if (SDL_GetGamepadFromID(id) || (hidden && !SDL_IsJoystickVirtual(id)))        // tests do not take the player's
        return;
    SDL_Gamepad *g = SDL_OpenGamepad(id);
    if (!g)
        return note("a controller that cannot be opened: %s", SDL_GetError());
    const SDL_GUID kind = SDL_GetGamepadGUIDForID(id);
    const std::string serial = SDL_GetGamepadSerial(g) ? SDL_GetGamepadSerial(g) : "";
    Seat *to = nullptr;
    for (int exact = 2; exact >= 0 && !to; exact--)                                // the one that it had; one that had such a controller; the first free one
        for (Seat &s : seats) {
            if (to || s.pad || (chosenSettings.keys && &s == seats + keysSeat))
                continue;
            if (!exact || (s.lost && !memcmp(&kind, &s.kind, sizeof kind) && (exact == 1 || (!serial.empty() && s.serial == serial))))
                to = &s;
        }
    if (!to) {
        note("a fifth controller: %s", SDL_GetGamepadName(g));
        return SDL_CloseGamepad(g);
    }
    *to = {g, kind, serial, false};
    SDL_SetGamepadPlayerIndex(g, int(to - seats));                                 // its lights
    note("player %d: %s", int(to - seats) + 1, SDL_GetGamepadName(g));
}

void seatKeys()                             // where the keyboard plays, as the settings have it
{
    static int had = 0;
    if (had == chosenSettings.keys && keysSeat >= 0)
        return;
    had = chosenSettings.keys, keysSeat = had ? -1 : 0;
    for (int p = 0; p < 4 && keysSeat < 0; p++)
        if (!seats[p].pad)
            keysSeat = p, seats[p].lost = false;
    note("the keyboard is player %d", keysSeat + 1);
}

void pretend()                              // the controllers that only tests have (--press "100 plug2, 200 cross2")
{
    static SDL_JoystickID ids[5] = {};
    static SDL_Joystick *pads[5] = {};
    for (int n = 1; n < 5; n++) {
        unsigned b = 0;
        for (const Press &p : presses)
            if (p.pad == n && pictures >= p.from && pictures < p.to)
                b |= p.buttons;
        if (b & PLUG && !ids[n]) {
            SDL_VirtualJoystickDesc d;
            SDL_INIT_INTERFACE(&d);
            d.type = SDL_JOYSTICK_TYPE_GAMEPAD, d.naxes = SDL_GAMEPAD_AXIS_COUNT, d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT, d.name = "Pretended controller";
            ids[n] = SDL_AttachVirtualJoystick(&d), pads[n] = SDL_OpenJoystick(ids[n]);
        }
        if (b & PULL && ids[n])
            SDL_CloseJoystick(pads[n]), SDL_DetachVirtualJoystick(ids[n]), ids[n] = 0, pads[n] = nullptr;
        if (!pads[n])
            continue;
        static const struct { unsigned from; SDL_GamepadButton to; } buttons[] = {{CROSS, SDL_GAMEPAD_BUTTON_SOUTH}, {CIRCLE, SDL_GAMEPAD_BUTTON_EAST}, {SQUARE, SDL_GAMEPAD_BUTTON_WEST},
            {TRIANGLE, SDL_GAMEPAD_BUTTON_NORTH}, {START, SDL_GAMEPAD_BUTTON_START}, {SELECT, SDL_GAMEPAD_BUTTON_BACK}, {UP, SDL_GAMEPAD_BUTTON_DPAD_UP}, {DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
            {LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT}, {RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT}, {L1, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER}, {R1, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER}};
        for (auto &k : buttons)
            SDL_SetJoystickVirtualButton(pads[n], k.to, b & k.from);
        SDL_SetJoystickVirtualAxis(pads[n], SDL_GAMEPAD_AXIS_LEFTX, b >> 19 & 1 ? 32767 : b >> 18 & 1 ? -32767 : 0);
        SDL_SetJoystickVirtualAxis(pads[n], SDL_GAMEPAD_AXIS_LEFTY, b >> 17 & 1 ? 32767 : b >> 16 & 1 ? -32767 : 0);
    }
}

MenuInput mouse;                            // since the last turn
bool menuKey = false;                       // F1 was pressed

void events()
{
    pretend();
    SDL_Event e;
    while (SDL_PollEvent(&e))
        switch (e.type) {
        case SDL_EVENT_QUIT:
            leave(0);
        case SDL_EVENT_KEY_DOWN:
            if (!e.key.repeat) {
                const bool command = e.key.mod & SDL_KMOD_GUI;          // the Mac's own ways, beside those of other machines
                if (!command && keysSeat >= 0 && !(e.key.key >= SDLK_F1 && e.key.key <= SDLK_F12))
                    seats[keysSeat].lost = false;               // whoever lost the controller plays on with the keyboard
                if (e.key.key == SDLK_F1 || (command && e.key.key == SDLK_COMMA))
                    menuKey = true;
                if (e.key.key == SDLK_F11 || (e.key.key == SDLK_RETURN && e.key.mod & (SDL_KMOD_ALT | SDL_KMOD_GUI)) || (command && e.key.key == SDLK_F))
                    chosenSettings.screen = !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN), settingsSave();
            }
            break;
        case SDL_EVENT_MOUSE_MOTION: {
            const float d = SDL_GetWindowPixelDensity(window);
            mouse.x = e.motion.x * d, mouse.y = e.motion.y * d;
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            const float d = SDL_GetWindowPixelDensity(window);
            if (e.button.button == SDL_BUTTON_LEFT)
                mouse.x = e.button.x * d, mouse.y = e.button.y * d, mouse.click = true;
            break;
        }
        case SDL_EVENT_DROP_FILE:               // an image of the disc, drawn onto the window
            if (e.drop.data)
                chosen = e.drop.data, asked = true;
            break;
        case SDL_EVENT_GAMEPAD_ADDED:
            sit(e.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            if (static int first = 3; first > 0)
                first--, note("controller button %s", SDL_GetGamepadStringForButton(SDL_GamepadButton(e.gbutton.button)));
            break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED: note("%s", "the window is in front"); break;
        case SDL_EVENT_WINDOW_FOCUS_LOST: note("%s", "the window is behind"); break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            for (Seat &s : seats)
                if (s.pad && SDL_GetGamepadID(s.pad) == e.gdevice.which) {
                    note("player %d's controller is gone", int(&s - seats) + 1);
                    SDL_CloseGamepad(s.pad);
                    s.pad = nullptr, s.lost = true;
                }
            break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            if (e.window.data1 > 0 && e.window.data2 > 0)
                pictureSize(e.window.data1, e.window.data2);
            break;
        }
}

double seconds() { return double(SDL_GetTicksNS()) * 1e-9; }
const double PERIOD = 1001.0 / 60000;       // of the game's pictures
double tick = 0;                            // when the last one was due

void showLater()
{
    for (;;) {
        double at;
        {
            std::unique_lock<std::mutex> turn(later.mutex);
            later.woken.wait(turn, [] { return later.next <= later.each; });
            at = later.from + (later.next - 1) * PERIOD / later.each;
        }
        if (const double now = seconds(); at > now)
            SDL_DelayPrecise(Uint64((at - now) * 1e9));
        std::lock_guard<std::mutex> turn(later.mutex);
        gpu->again(float(later.next) / float(later.each));
        gpu->present(later.look);
        if (++later.next > later.each)
            later.woken.notify_all();
    }
}

// How many pictures are shown for each of the game's
int picturesEach()
{
    float most = float(rate ? rate : chosenSettings.rate);
    if (most < 1 && window) {
        const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
        most = m ? m->refresh_rate : 60;
    }
    return std::clamp(int(most / 59), 1, 4);
}

SDL_AudioStream *speaker = nullptr;
std::string remembered;                     // the file with the name of the disc's image
std::string ownFolder;                      // of the program: the player's own textures in "textures"

// ---------------------------------------------------------------- the program's own menu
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
} title;
const long titleUntil = getenv("TITLE_UNTIL") ? atol(getenv("TITLE_UNTIL")) : 0;       // for tests: plays at that picture, and the pictures and --press count from the game's first one on
unsigned blocked[4];                        // held since the menu was closed
unsigned buttonsOf(int player, float *axes);
MenuAbout about;
std::string cards;                          // the folder that stands for the memory card

void screenSize(int &w, int &h)
{
    w = gpu->width(), h = gpu->height();
    if (!hidden)
        SDL_GetWindowSizeInPixels(window, &w, &h);
}

// Once a picture: what the menu is told, and what it shows
MenuWish menuTurn()
{
    static unsigned held = 0;
    static double again = 0;                // when a direction that is held counts once more
    static bool was = false;
    unsigned b = 0;
    for (int p = 0; p < 4; p++) {
        float axes[4] = {};
        if (p != keysSeat && !seats[p].pad)
            continue;
        b |= buttonsOf(p, axes);
        b |= (axes[3] < -0.6f ? UP : 0) | (axes[3] > 0.6f ? DOWN : 0) | (axes[2] < -0.6f ? LEFT : 0) | (axes[2] > 0.6f ? RIGHT : 0);
    }
    const unsigned arrows = UP | DOWN | LEFT | RIGHT;
    unsigned fresh = b & ~held;
    if (fresh & arrows)
        again = seconds() + 0.4;
    else if (b & arrows && seconds() > again)
        fresh |= b & arrows, again = seconds() + 0.1;
    const bool both = (b & (L3 | R3)) == (L3 | R3) && b != held && fresh & (L3 | R3);
    held = b;
    const bool toggle = std::exchange(menuKey, false) || both;
    MenuInput in = std::exchange(mouse, MenuInput());
    MenuWish wish = MenuWish::NOTHING;
    if (toggle && host.on && !title.on) {
        if (menuIsOpen())
            menuClose(), wish = MenuWish::CLOSED;
        else
            menuOpen(false);
    } else if (menuIsOpen()) {
        in.up = fresh & UP, in.down = fresh & DOWN, in.left = fresh & LEFT, in.right = fresh & RIGHT, in.choose = fresh & (CROSS | START), in.back = fresh & CIRCLE, in.previous = fresh & L1, in.next = fresh & R1;
        wish = menuInput(in, about);
    }
    if (menuIsOpen()) {
        int w = 0, h = 0;
        bool another = false;
        screenSize(w, h);
        const SDL_DisplayMode *m = hidden ? nullptr : SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
        about.rate = m ? int(std::lround(m->refresh_rate)) : 0;
        const std::vector<uint8_t> &p = menuPicture(w, h, about, another);
        if (another || !was) {
            static const bool bare = getenv("BARE");        // for tests: what is behind the menu
            const auto turn = drawing();
            bare ? gpu->overlay({}, 0, 0) : gpu->overlay(p, w, h);
        }
    } else if (was) {
        for (unsigned &x : blocked)
            x = ~0u;
        const auto turn = drawing();
        gpu->overlay({}, 0, 0);
    }
    if (was != menuIsOpen() && !hidden)
        menuIsOpen() ? SDL_ShowCursor() : SDL_HideCursor();
    was = menuIsOpen();
    return wish;
}

// Looks at an image of a disc and says what it is
void lookAt(const std::string &image)
{
    about.disc = image.substr(image.find_last_of("/\\") + 1), about.good = false;
    if (image.empty())
        about.says = "Choose the image of your own disc (.iso), or drag the file onto this window. The American version is needed.";
    else if (!disc::open(image.c_str()))
        about.says = disc::problem.rfind("cannot open", 0) == 0 ? "This file cannot be opened. Has it been moved?" : "This is not an image of the game's disc.";
    else if (disc::whole("SLUS_205.65").empty())
        about.says = "This is another version of the game. Only the American one (SLUS-20565) can be played.";
    else
        about.says = "The American version. Ready to play.", about.good = true;
}
void lookAround()                           // the saved games and the controllers
{
    int games = 0;
    time_t last = 0;
    std::error_code bad;
    for (const auto &f : std::filesystem::recursive_directory_iterator(cards, bad))
        if (f.path().filename().string().find("_slot") != std::string::npos) {
            struct stat s = {};
            games++;
            if (!stat(f.path().string().c_str(), &s))
                last = std::max(last, s.st_mtime);
        }
    char when[80] = "";
    if (last)
        {
        const tm then = *localtime(&last);
        const time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()), day = now - 86400;
        char t[64];
        const auto same = [&](time_t d) { const tm o = *localtime(&d); return o.tm_year == then.tm_year && o.tm_yday == then.tm_yday; };
        strftime(t, sizeof t, same(now) ? "today, %H:%M" : same(day) ? "yesterday, %H:%M" : "%e %B %Y, %H:%M", localtime(&last));
        about.lastSaved = t[0] == ' ' ? t + 1 : t;
        strftime(when, sizeof when, games == 1 ? ", from %d.%m.%Y, %H:%M" : ", the last from %d.%m.%Y, %H:%M", localtime(&last));
        }
    else
        about.lastSaved.clear();
    about.saves = games ? std::to_string(games) + (games == 1 ? " saved game" : " saved games") + when : "None yet";
    about.controllers.clear();
    const int there = int(std::count_if(seats, seats + 4, [](const Seat &s) { return s.pad; }));
    const bool several = there > 1 || (there && chosenSettings.keys);           // then with the players' numbers
    for (int p = 0; p < 4; p++) {
        const bool keys = chosenSettings.keys && keysSeat == p;
        if (!seats[p].pad && !(keys && there))
            continue;
        const char *name = keys ? "Keyboard" : SDL_GetGamepadName(seats[p].pad);
        about.controllers += (about.controllers.empty() ? "" : ", ") + (several ? std::to_string(p + 1) + " " : "") + (name ? name : "Controller");
    }
    if (!there)
        about.controllers = "None. Keyboard: WASD to walk, Space, K, I and L for the buttons";
}

void nextPicture()                          // of the screen before the game, for tests
{
    pictures++;
    if (std::find(also.begin(), also.end(), pictures) != also.end())
        save(shot.substr(0, shot.rfind('.')) + "-" + std::to_string(pictures) + ".png");
    if (pictures == lastPicture) {
        if (!shot.empty())
            save(shot);
        leave(0);
    }
}

void applySettings();
void volume();
void applySettings()
{
    if (!settingsChanged())
        return;
    const Settings &s = chosenSettings;
    seatKeys();
    host_camera = float(s.camera) / 100;
    volume();
    const bool full = SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN;
    if (full != (s.screen == 1))
        SDL_SetWindowFullscreen(window, s.screen == 1);
    {
        const auto turn = drawing();
        render::Gpu::Choice c = {s.smooth != 0, s.shadows != 0, s.edges && s.lines != 1, s.textures ? ownFolder + "textures" : "", fast, getenv("WRITE_TEXTURES") ? getenv("WRITE_TEXTURES") : ""};
        const bool again = c.fineShadows != gpu->choice.fineShadows || c.smoothEdges != gpu->choice.smoothEdges, others = c.textures != gpu->choice.textures;
        gpu->choice = c;
        if (again)
            gpu->refresh();
        if (others)
            gpu->forget();
    }
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    if (w > 0 && h > 0)
        pictureSize(w, h);
}
// ---------------------------------------------------------------- the start screen. At first there is only the night; the game begins behind it and shows a level, and when somebody wants to
// play, that ends, and the game is brought back to where it was before (platform/keep.h)
std::string image;                          // of the disc that is played
std::vector<std::string> arguments;         // of the program, without the image
double complaintUntil = 0;                  // about another image that was chosen
void complain(const std::string &what)      // and back to the one in use, which can be played all the same
{
    const std::string text = what;
    lookAt(image);
    about.complaint = text, complaintUntil = seconds() + 6;
}
jmp_buf beforeLevel;
uint64_t numbersBefore = 0;                 // how the processor calculates there
const char *const LEVEL = "kelethin";
const int LIGHTS = int(std::size(render::Gpu::Night().lights));
struct Flame { float x, y, size, asideX, asideY, strength, wanted; bool lamp; const void *object; };        // aside: from the object's place to the middle of its light, for size 1
std::vector<Flame> flames;                  // in the picture that is drawn next
bool flamesAsked = true;                    // which ones can be seen is to be found out

// Tests go by pictures and not by the clock
double now() { return fast || recording ? double(title.turns) * PERIOD : seconds(); }
float towards(float from, float to, float step) { return to > from ? std::min(to, from + step) : std::max(to, from - step); }

void volume()
{
    if (speaker)
        SDL_SetAudioStreamGain(speaker, float(chosenSettings.volume) / 100 * (title.on ? 0.6f * title.loud * title.loud * (1 - title.dark) : 1));
}

[[noreturn]] void startAnew()               // with another disc
{
    std::vector<std::string> all = arguments;
    if (std::find(all.begin(), all.end(), "--start") == all.end())
        all.push_back("--start");
    all.push_back(image);
    std::vector<char *> list;
    for (std::string &a : all)
        list.push_back(a.data());
    list.push_back(nullptr);
    char self[4096] = "";
#ifdef __APPLE__
    uint32_t size = sizeof self;
    _NSGetExecutablePath(self, &size);
#else
    if (readlink("/proc/self/exe", self, sizeof self - 1) < 0)
        self[0] = 0;
#endif
    note("another disc: %s", image.c_str());
    if (!attempt.empty())
        remove(attempt.c_str());
    drawing().release();
    gpu.reset();
    SDL_Quit();
    fflush(nullptr);
    for (int f = 3; f < 256; f++)
        fcntl(f, F_SETFD, FD_CLOEXEC);
    execv(self, list.data());
    _Exit(1);
}

void remember()
{
    std::error_code bad;
    const std::filesystem::path whole = std::filesystem::absolute(image, bad);      // the program may be started from somewhere else the next time
    std::ofstream(remembered) << (bad ? image : whole.string()) << "\n";
}

// An image was chosen. The game that runs behind the menu reads from the disc it has, so that one is opened again in any case
void consider(const std::string &other)
{
    if (!host.on) {                         // nothing runs yet
        const MenuAbout before = about;
        lookAt(other);
        if (about.good || !before.good)
            image = other;
        else
            complain(about.says);
        menuOpen(true, about.good ? 0 : 1);
        return;
    }
    struct stat a = {}, b = {};
    const bool same = !stat(other.c_str(), &a) && !stat(image.c_str(), &b) && a.st_dev == b.st_dev && a.st_ino == b.st_ino;
    lookAt(other);
    if (about.good && !same) {
        image = other, remember();
        startAnew();
    }
    if (!about.good)
        complain(about.says);
    else if (!disc::open(image.c_str()))
        note("%s", "the disc's image is gone");
    menuOpen(true, about.good ? 0 : 1);
}

// Once a picture: the window, the menu and what is chosen in it
void titleTurn()
{
    static double looked = -10;
    title.turns++;
    events();
    applySettings();
    auto again = [] {                       // the menu is drawn anew, with what it says now: a mouse where nothing is
        MenuInput in;
        in.x = in.y = 0;
        menuInput(in, about);
    };
    if (seconds() > looked + 1) {
        const std::string before = about.saves + about.controllers;
        lookAround(), looked = seconds();
        if (before != about.saves + about.controllers)
            again();
    }
    if (!about.complaint.empty() && seconds() > complaintUntil)
        about.complaint.clear();
    MenuWish wish = menuTurn();
    if (titleUntil && title.turns == titleUntil)
        wish = MenuWish::PLAY;
    if (asked) {
        asked = false;
        if (!chosen.empty() && !title.plays)
            consider(chosen);
    }
    switch (wish) {
    case MenuWish::PLAY:
        title.plays = true, title.from = now();
        menuClose(), menuTurn();
        break;
    case MenuWish::DISC: {
        static const SDL_DialogFileFilter kinds[] = {{"Image of the disc", "iso;bin;img"}, {"All files", "*"}};
        chosen.clear();
        if (const char *test = getenv("CHOOSE"))        // for tests: the file that is chosen
            chosen = test, asked = true;
        else
            SDL_ShowOpenFileDialog(picked, nullptr, window, kinds, 2, nullptr, false);
        break;
    }
    case MenuWish::FOLDER: {
        std::string url = "file://";
        for (char c : std::filesystem::absolute(cards).string())
            url += c == ' ' ? std::string("%20") : std::string(1, c);
        if (!hidden)
            SDL_OpenURL(url.c_str());
        break;
    }
    case MenuWish::QUIT: leave(0);
    default: break;
    }
}

// The night as it is in this picture. Only while nobody else draws
void titleNight()
{
    const double t = now();
    const float step = title.last < 0 ? 0 : float(std::clamp(t - title.last, 0.0, 0.1));
    title.last = t;
    const bool shown = title.level == Title::SHOWN;
    if (shown && title.ready >= 8)
        title.town = towards(title.town, 1, step / 2.5f), title.loud = towards(title.loud, 1, step / 4);
    if (title.plays)
        title.dark = getenv("TITLE_CUT") ? 1 : towards(title.dark, 1, step);      // TITLE_CUT: for tests
    volume();
    render::Gpu::Night &n = gpu->night;
    n.on = true, n.time += step, n.town = shown ? title.town : 0;
    n.count = 0;
    for (Flame &f : flames) {
        f.strength = towards(f.strength, f.wanted, step);
        if (shown && f.strength > 0 && n.count < LIGHTS)
            n.lights[n.count++] = {f.x + f.asideX * f.size, f.y + f.asideY * f.size, f.strength, f.lamp};
    }
    // the light beside the chosen line, which glides to the next one. The menu is as large as the window, the picture has its own shape and stands in the middle
    float x = 0, y = 0;
    int w = 0, h = 0;
    screenSize(w, h);
    const bool lit = menuIsOpen() && menuLight(x, y);
    if (lit) {
        const float scale = std::min(float(w) / float(gpu->width()), float(h) / float(gpu->height())), pw = scale * float(gpu->width()), ph = scale * float(gpu->height());
        x = (x - (float(w) - pw) / 2) / pw, y = (y - (float(h) - ph) / 2) / ph;
        const float k = n.glow < 0.02f ? 1 : 1 - std::exp(-step * 12);
        n.glowX += (x - n.glowX) * k, n.glowY += (y - n.glowY) * k;
    }
    n.glow = towards(n.glow, lit ? 1 : 0, step * 3);
    if (static const long each = getenv("FLAMES") ? atol(getenv("FLAMES")) : 0; each && title.turns % each == 0) {       // for tests
        printf("picture %ld: town %.2f dark %.2f loud %.2f glow %.3f %.3f %.2f;", pictures, double(n.town), double(title.dark), double(title.loud), double(n.glowX), double(n.glowY), double(n.glow));
        for (int i = 0; i < n.count; i++)
            printf(" %s %.3f,%.3f (%.2f)", n.lights[i].lamp ? "lamp" : "fire", double(n.lights[i].x), double(n.lights[i].y), double(n.lights[i].strength));
        printf("\n");
    }
}

render::Look titleLook(render::Look look)
{
    const float k = (1 - title.dark) * (1 - title.dark);
    look.red *= k, look.green *= k, look.blue *= k;
    return look;
}

// How long the menu did not answer, for tests: GAPS=33 tells of everything longer than that
void gap()
{
    static const double most = getenv("GAPS") ? atof(getenv("GAPS")) / 1000 : 0;
    static double last = 0, longest = 0;
    const double t = seconds();
    if (most > 0 && last > 0 && t - last > most)
        longest = std::max(longest, t - last), printf("gap: %.0f ms at %.2f s, picture %ld, longest %.0f\n", (t - last) * 1000, t, pictures, longest * 1000);
    last = t;
}

// Shows the start screen while the game is busy or has not begun
void titlePicture()
{
    static double last = 0;
    static const std::thread::id main = std::this_thread::get_id();
    if (title.level == Title::NOT_YET && coreLoadingScreenRunning)
        title.level = Title::LOADS;
    const bool whole = title.level == Title::SHOWN && title.ready;          // the game's own pictures come
    if (!title.on || whole || seconds() - last < 1.0 / 60 || std::this_thread::get_id() != main)
        return;
    Own own;
    last = seconds();
    if (title.level == Title::SHOWN)
        title.covered = true;               // this picture is not whole
    titleTurn();
    {
        const auto turn = drawing();
        titleNight();
        gpu->finish();
        gpu->present(titleLook({}));
    }
    gap();
    if (coreLoadingScreenRunning)
        drawFrameNm++;                      // as its loading screen does: the game goes by it when it unpacks textures
    nextPicture();
}
void titleLoads()                           // host.loads
{
    titlePicture();
    if (title.plays && title.dark >= 1 && title.canLeave && title.level != Title::SHOWN) {       // not to be waited for
        hostLeaves();
        longjmp(beforeLevel, 1);
    }
}
void titleWait()                            // one picture, when there is nothing else to do
{
    titlePicture();
    SDL_Delay(hidden ? 1 : 4);
}

// The view: slowly around the place from where the level looks best
bool titleView(float *eye, float *toward)
{
    hudNoDraw = 1;
    if (title.level == Title::NOT_YET && coreLoadingScreenRunning)
        title.level = Title::LOADS;
    const double t = title.levelFrom ? now() - title.levelFrom : 0;
    const float from[3] = {-700, -3600, 90}, to[3] = {-1500, -2650, 200};
    float d[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
    const float l = std::sqrt(d[0] * d[0] + d[1] * d[1]);
    const float side = float(7 * std::sin(t * 2 * M_PI / 71)), rise = float(3 * std::sin(t * 2 * M_PI / 47)), turn = float(0.006 * std::sin(t * 2 * M_PI / 89)), nod = float(0.003 * std::sin(t * 2 * M_PI / 61));
    eye[0] = from[0] - d[1] / l * side, eye[1] = from[1] + d[0] / l * side, eye[2] = from[2] + rise;
    const float x = d[0] - d[1] * turn, y = d[1] + d[0] * turn, z = d[2] + l * nod, whole = std::sqrt(x * x + y * y + z * z);
    toward[0] = x / whole, toward[1] = y / whole, toward[2] = z / whole;
    return true;
}

// Where the flames stand in the picture that is about to be drawn: the camera is still the one that it was made with
void titleFlames()
{
    FlameSeen seen[128];
    const int n = seeFlames(seen, 128);
    std::vector<Flame> all;
    for (int i = 0; i < n; i++) {
        const FlameSeen &s = seen[i];
        const float x = 0.5f + (s.x - 0.5f) / host_wide;
        if (x < -0.1f || x > 1.1f || s.y < -0.1f || s.y > 1.1f)
            continue;
        Flame f = {x, s.y, 1000 / s.depth, 0, 0, 0, 0, s.lamp, s.object};
        for (const Flame &old : flames)
            if (old.object == s.object)
                f.asideX = old.asideX, f.asideY = old.asideY, f.strength = old.strength, f.wanted = old.wanted;
        all.push_back(f);
    }
    std::sort(all.begin(), all.end(), [](const Flame &a, const Flame &b) { return a.wanted != b.wanted ? a.wanted > b.wanted : a.size > b.size; });
    flames = all;
}
// Which of them can be seen: where one is, the picture is bright and warm. Houses and trees hide the others, and the view hardly moves, so once is enough
void titleLook()
{
    const int w = gpu->width(), h = gpu->height();
    const std::vector<uint8_t> p = gpu->picture();
    std::vector<const Flame *> seen;
    std::sort(flames.begin(), flames.end(), [](const Flame &a, const Flame &b) { return a.size > b.size; });
    for (Flame &f : flames) {
        const int r = std::max(3, int(float(h) * 0.046f * f.size)), cx = int(f.x * float(w)), cy = int(f.y * float(h));
        double warm = 0, sumX = 0, sumY = 0;
        for (int y = std::max(0, cy - r); y <= std::min(h - 1, cy + r); y++)
            for (int x = std::max(0, cx - r); x <= std::min(w - 1, cx + r); x++)
                if (const uint8_t *c = &p[size_t(y * w + x) * 4]; c[0] > 190 && c[1] > 105 && c[2] * 4 < c[0] * 3)
                    warm++, sumX += x, sumY += y;
        const float one = float(h) / 1080, strength = float(warm) / (one * one) / 360;      // a close torch has 1
        if (strength < 0.03f)
            continue;
        const float x = float(sumX / warm) / float(w), y = float(sumY / warm) / float(h);
        if (std::any_of(seen.begin(), seen.end(), [&](const Flame *o) { return std::fabs(o->x + o->asideX * o->size - x) * float(w) < 0.02f * float(h) && std::fabs(o->y + o->asideY * o->size - y) < 0.02f; }))
            continue;                       // the light of one in front
        f.asideX = (x - f.x) / f.size, f.asideY = (y - f.y) / f.size, f.wanted = std::max(f.wanted, std::min(1.0f, 0.25f + strength));
        seen.push_back(&f);
    }
}

// The game's picture of the level, in place of show()
void titleShow(render::Look look)
{
    if (title.level == Title::LOADS && !coreLoadingScreenRunning)
        title.level = Title::SHOWN, title.levelFrom = now(), flamesAsked = true;
    if (title.level != Title::SHOWN)
        return titleLoads();
    const bool busy = gpu->counts.absent || texturesAreLoading || texturesAreDecompressing || decodeQHead != decodeQTail;
    static int w = 0, h = 0;
    if (std::exchange(w, gpu->width()) != gpu->width() || std::exchange(h, gpu->height()) != gpu->height())
        flamesAsked = true;
    if (title.ready < 8)
        title.ready = (busy || std::exchange(title.covered, false)) && now() - title.levelFrom < 8 ? 0 : title.ready + 1;
    const int each = fast || recording || title.ready < 8 ? 1 : picturesEach();
    gpu->between = each > 1;
    auto turn = drawing();
    titleNight();
    const float first = each > 1 ? 1.0f / float(each) : 1;
    static int asks = 0;
    asks = flamesAsked ? 3 : asks;
    flamesAsked = false;
    if (asks && title.ready >= 4) {         // three times, since flames flicker; without the night, which covers the picture then
        asks--;
        gpu->night.on = false;
        gpu->finish(1);
        titleLook();
        gpu->night.on = true;
        gpu->again(first);
    } else
        gpu->finish(first);
    look = titleLook(look);
    gpu->present(look);
    if (each > 1) {
        later.each = each, later.next = 2, later.look = look, later.from = tick;
        later.woken.notify_all();
    }
    turn.unlock();
    gap();
    if (title.plays && title.dark >= 1)
        endShownLevel();
}

// host_title: the game is set up and about to show its first logo
void titleLevel()
{
#if defined(__aarch64__)
    __asm__ volatile("mrs %0, fpcr" : "=r"(numbersBefore));
#endif
    {
        Own own;
        disc::File f;
        int tries = 0;
        attempt = ownFolder + "trying.txt";
        std::ifstream(attempt) >> tries;
        const bool there = disc::find((std::string("\\BG\\DATA\\") + LEVEL + ".gob").c_str(), f);
        // Twice the program ended meanwhile: this time without the level. The next time it gets another chance, for it may have been something else
        if (tries >= 2)
            remove(attempt.c_str());
        if (!there || tries >= 2 || title.plays || getenv("NO_TITLE_LEVEL") || !keepGame())
            note("no level behind the start screen: %s, tried %d times", there ? "there" : "not there", tries), attempt.clear();
        else
            std::ofstream(attempt) << tries + 1 << "\n";
    }
    if (!attempt.empty()) {
        host.saves = nullptr;               // nothing is read from the card, and nothing written
        host_view = titleView;
        if (!setjmp(beforeLevel))
            title.canLeave = true, showLevel(LEVEL);
        title.canLeave = false;
#if defined(__aarch64__)
        __asm__ volatile("msr fpcr, %0" : : "r"(numbersBefore));
#endif
        title.level = Title::OVER;
        host_view = nullptr;
        host.saves = cards.c_str();
        const int others = returnGame();
        Own own;
        note("the level behind the start screen has ended, %d places are not as before", others);
        remove(attempt.c_str()), attempt.clear();
        const auto turn = drawing();
        gpu->forget();
        gpu->night.town = 0;
    }
    Own own;
    while (!title.plays || title.dark < 1)
        titleWait();
    host.loads = nullptr, host_title = nullptr;
    const auto turn = drawing();
    title.on = false;
    if (titleUntil)
        pictures = 0;
    gpu->night = render::Gpu::Night();
    gpu->finish();
    gpu->present({0, 0, 0, 1});
    volume();
    for (unsigned &x : blocked)
        x = ~0u;
}

void blank()
{
    Own own;
    if (title.on && title.level == Title::SHOWN)
        titleTurn();
    else if (title.on)
        titlePicture();
    else {
        events();
        applySettings();
        menuTurn();
    }
    static double next = 0;
    const double now = seconds();
    if (now > next + 0.1)
        next = now;                         // it was busy for longer: no hurry afterwards
    next += PERIOD;
    tick = std::max(next, now);
    hostPicture(), host.due = tick + PERIOD;
    if (recording) {
        int16_t samples[2 * 801];
        soundRender(samples, 801);
        if (title.on)
            for (int16_t &x : samples)
                x = int16_t(float(x) * 0.6f * title.loud * title.loud * (1 - title.dark));
        fwrite(samples, 4, 801, recording);
    }
    const bool covered = title.on && title.level != Title::OVER && title.ready < 8;        // nobody sees the game's pictures yet: the sooner they are through the better
    if (covered)
        next = now;
    if (!fast && !covered && next > now)
        SDL_DelayPrecise(Uint64((next - now) * 1e9));
}

// The first entrance of a level, where there are some: "khathuun_katone"
std::string entrance(const std::string &level)
{
    for (int i = 0; const char *n = levelInTable(i); i++)
        if (level.find('_') == std::string::npos && std::string(n).substr(0, level.size() + 1) == level + "_")
            return n;
    return level;
}

// Walks about, hits, casts, opens and leaves every menu
void anything(int player, unsigned &b, float *axes)
{
    auto number = [&](long turn, unsigned kind) {
        uint32_t x = uint32_t(turn) * 2654435761u ^ randomSeed * 40503u ^ uint32_t(player + 1) * 977u ^ kind * 69069u;
        x ^= x >> 16, x *= 0x45D9F3Bu, x ^= x >> 15;
        return x * 0x45D9F3Bu >> 8;
    };
    if (randomPaused) {                             // out of every menu
        b |= pictures % 14 < 7 ? CIRCLE : 0;
        return;
    }
    const long walk = pictures / 50, press = pictures / 14;
    const unsigned w = number(walk, 1), p = number(press, 2);
    if (w % 4) {
        const float way = float(number(walk, 3) % 628) / 100;
        axes[2] = SDL_cosf(way), axes[3] = SDL_sinf(way);
    }
    if (number(pictures / 200, 4) % 8 == 0)
        axes[1] = number(pictures / 200, 5) % 2 ? 1.0f : -1.0f;
    static const unsigned usual[] = {CROSS, CROSS, CROSS, CROSS, SQUARE, SQUARE, TRIANGLE, TRIANGLE, CIRCLE, CIRCLE, L1, R1, L2, R2}, seldom[] = {START, SELECT, UP, DOWN, LEFT, RIGHT, UP, DOWN, LEFT, RIGHT, L3, R3, CIRCLE, CROSS};
    if (pictures % 14 < 7)
        b |= p % 5 == 0 ? seldom[p / 5 % std::size(seldom)] : p % 5 < 4 ? usual[p / 5 % std::size(usual)] : 0;
    if (number(pictures / 90, 6) % 3 == 0)
        b |= number(pictures / 90, 7) % 2 ? L1 : R1;        // held down: another set of buttons
}


// What is held down by controller, keyboard and tests; axes: right x, y, left x, y
unsigned buttonsOf(int player, float *axes)
{
    unsigned b = 0;
    if (SDL_Gamepad *g = seats[player].pad) {
        static const struct { SDL_GamepadButton from; unsigned to; } buttons[] = {
            {SDL_GAMEPAD_BUTTON_SOUTH, CROSS}, {SDL_GAMEPAD_BUTTON_EAST, CIRCLE}, {SDL_GAMEPAD_BUTTON_WEST, SQUARE}, {SDL_GAMEPAD_BUTTON_NORTH, TRIANGLE}, {SDL_GAMEPAD_BUTTON_BACK, SELECT},
            {SDL_GAMEPAD_BUTTON_START, START}, {SDL_GAMEPAD_BUTTON_LEFT_STICK, L3}, {SDL_GAMEPAD_BUTTON_RIGHT_STICK, R3}, {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, L1},
            {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, R1}, {SDL_GAMEPAD_BUTTON_DPAD_UP, UP}, {SDL_GAMEPAD_BUTTON_DPAD_DOWN, DOWN}, {SDL_GAMEPAD_BUTTON_DPAD_LEFT, LEFT}, {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, RIGHT}};
        for (auto &k : buttons)
            if (SDL_GetGamepadButton(g, k.from))
                b |= k.to;
        const SDL_GamepadAxis from[4] = {SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY};
        for (int i = 0; i < 4; i++)
            axes[i] = float(SDL_GetGamepadAxis(g, from[i])) / 32767;
        if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 8000)
            b |= L2;
        if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 8000)
            b |= R2;
    }
    if (player == keysSeat) {
        const bool *k = SDL_GetKeyboardState(nullptr);
        static const struct { SDL_Scancode from; unsigned to; } keys[] = {
            {SDL_SCANCODE_SPACE, CROSS}, {SDL_SCANCODE_J, CROSS}, {SDL_SCANCODE_L, CIRCLE}, {SDL_SCANCODE_ESCAPE, CIRCLE}, {SDL_SCANCODE_K, SQUARE}, {SDL_SCANCODE_I, TRIANGLE}, {SDL_SCANCODE_TAB, SELECT},
            {SDL_SCANCODE_RETURN, START}, {SDL_SCANCODE_Q, L1}, {SDL_SCANCODE_E, R1}, {SDL_SCANCODE_1, L2}, {SDL_SCANCODE_3, R2}, {SDL_SCANCODE_Z, L3}, {SDL_SCANCODE_C, R3},
            {SDL_SCANCODE_UP, UP}, {SDL_SCANCODE_DOWN, DOWN}, {SDL_SCANCODE_LEFT, LEFT}, {SDL_SCANCODE_RIGHT, RIGHT}};
        for (auto &key : keys)
            if (k[key.from] && !(SDL_GetModState() & SDL_KMOD_GUI) && !(key.from == SDL_SCANCODE_RETURN && SDL_GetModState() & SDL_KMOD_ALT))         // shortcuts are not for the game
                b |= key.to;
        for (const Press &p : presses)
            if (!p.pad && !(title.on && titleUntil) && pictures >= p.from && pictures < p.to)
                b |= p.buttons;
        const float x = float(k[SDL_SCANCODE_D] || b >> 19 & 1) - float(k[SDL_SCANCODE_A] || b >> 18 & 1), y = float(k[SDL_SCANCODE_S] || b >> 17 & 1) - float(k[SDL_SCANCODE_W] || b >> 16 & 1);
        const float both = x != 0 && y != 0 ? 0.7071f : 1;
        if (x != 0 || y != 0)
            axes[2] = x * both, axes[3] = y * both;
        const float cx = float(k[SDL_SCANCODE_H]) - float(k[SDL_SCANCODE_F]), cy = float(k[SDL_SCANCODE_G]) - float(k[SDL_SCANCODE_T]);
        if (cx != 0 || cy != 0)
            axes[0] = cx, axes[1] = cy;
    }
    static const long randomFrom = getenv("RANDOM_FROM") ? atol(getenv("RANDOM_FROM")) : 0;       // first the buttons of --press, to load a game
    if (randomSeed && pictures >= randomFrom)
        anything(player, b, axes);
    return b;
}

bool pad(int player, uint8_t *data)
{
    Own own;
    // The keyboard is always there; but when the controller beside it drops out, the game says so and waits, until somebody takes the keyboard instead
    if (!seats[player].pad && !(player == keysSeat && !seats[player].lost) && !(randomSeed && player < host_players))
        return false;
    float axes[4] = {}, l1 = 0, r1 = 0;
    unsigned b = buttonsOf(player, axes);
    blocked[player & 3] &= b;               // what was still held when the menu closed was not meant for the game
    b &= ~blocked[player & 3];
    if (menuIsOpen() || title.on)
        b = 0, axes[0] = axes[1] = axes[2] = axes[3] = 0;
    l1 = b & L1 ? 1 : 0, r1 = b & R1 ? 1 : 0;
    memset(data, 0, 32);
    data[1] = 0x79;
    data[2] = uint8_t(~(b >> 8)), data[3] = uint8_t(~b);
    for (int i = 0; i < 4; i++)
        data[4 + i] = uint8_t(std::clamp(axes[i] * 127.5f + 127.5f, 0.0f, 255.0f) + 0.5f);
    data[16] = uint8_t(l1 * 255), data[17] = uint8_t(r1 * 255);
    return true;
}

void rumble(int player, int small, int big)
{
    Own own;
    if (chosenSettings.rumble && !title.on && seats[player].pad)
        SDL_RumbleGamepad(seats[player].pad, Uint16(big * 257), small ? 0x8000 : 0, 500);
}

void show(int fresh, int red, int green, int blue, bool black)
{
    Own own;
    render::Look look;
    if (static const double late = getenv("LATE") ? atof(getenv("LATE")) / 1000 : 0; late > 0) {        // for tests: every picture that came later than so many milliseconds after the one before
        static double last = 0;
        if (const double now = seconds(); last && now - last > late)
            printf("late: picture %ld after %.0f ms\n", pictures, (now - last) * 1000);
        last = seconds();
    }
    look.red = black ? 0 : float(red) / 128, look.green = black ? 0 : float(green) / 128, look.blue = black ? 0 : float(blue) / 128;
    look.fresh = float(fresh) / 128;
    // The game makes 60 pictures a second and counts on it; a faster display gets others in between, drawn from the last two.
    const int each = fast || recording ? 1 : picturesEach();
    gpu->between = each > 1 || timeOf < 1;
    if (!chosenSettings.blur)
        look.fresh = 1;
    if (title.on) {
        const bool counted = title.level != Title::SHOWN;
        titleShow(look);
        if (counted)                        // as a picture of the start screen
            return;
        return nextPicture();
    }
    look.fresh = 1 - std::pow(1 - std::clamp(look.fresh, 0.0f, 1.0f), 1.0f / float(each));
    auto turn = drawing();
    gpu->finish(each > 1 ? 1.0f / float(each) : timeOf);
    gpu->present(look);
    if (each > 1) {
        later.each = each, later.next = 2, later.look = look, later.from = tick;
        later.woken.notify_all();
    }
    turn.unlock();
    if (getenv("ABSENT")) {
        static long since = 0, most = 0, why[4];
        if (gpu->counts.absent || texturesAreLoading || texturesAreDecompressing || decodeQHead != decodeQTail)     // the game leaves out what has no texture yet
            since = since ? since : pictures, most = std::max(most, gpu->counts.absent), why[0] += gpu->counts.absent > 0, why[1] += texturesAreLoading, why[2] += texturesAreDecompressing, why[3] += decodeQHead != decodeQTail;
        else if (since)
            printf("absent: from picture %ld for %ld: %ld left out, %ld loading, %ld unpacking, %ld waiting\n", since, pictures - since, why[0], why[1], why[2], why[3]), since = most = 0, memset(why, 0, sizeof why);
    }
    if (getenv("CLOCK") && pictures % 60 == 0) {
        static double last = 0;
        const double t = seconds();
        static int stepsBefore = 0;
        printf("steps of the game: %.1f a second, difficulty %.2f / %d; ", last ? (frameNm - stepsBefore) / (t - last) : 0, double(worldDifficulty), gameDifficulty), stepsBefore = frameNm;
        printf("picture %ld: %.1f a second, %ld triangles, %ld draws, %.0f %% followed\n", pictures, last ? 60 / (t - last) : 0, gpu->counts.triangles, gpu->counts.draws, gpu->counts.followed * 100);
        last = t;
    }
    pictures++;
    if (std::find(also.begin(), also.end(), pictures) != also.end())
        save(shot.substr(0, shot.rfind('.')) + "-" + std::to_string(pictures) + ".png");
    if (static const long each = getenv("STATE") ? atol(getenv("STATE")) : 0; each && pictures % each == 0) {       // for tests
        unsigned a = 0, b = 0;
        randomStates(&a, &b);
        printf("state at %ld: step %d, random %08x %08x, %d players, difficulty %d, %d bytes used, largest free piece %d, %s\n", pictures, frameNm, a, b, nmPlayers, gameDifficulty,
               memTotalAllocations(), memBiggestFreeBlock(), levelName + 0x51);
    }
    if (const char *o = getenv("OBJECTS"); o && pictures == atol(o)) {          // what there is now, by kind
        static std::map<std::string, int> kinds;
        kinds.clear();
        visitObjects([](const ObjectSeen *o) { kinds[o->type]++; });
        for (auto &k : kinds)
            printf("%d %s, ", k.second, k.first.c_str());
        printf("\n");
    }
    if (tour && pictures > 200 && !levelName[0] && !coreLoadingScreenRunning) {
        static long since = 200;
        static int act = 0, number = -1;
        static unsigned fight = 0;
        cheatInvulnerability = 1;
        if ((pictures - since) % 90 == 60) {
            Spot s;
            if (nextFight(&s, fight++))
                movePlayer(&s);
        }
        randomPaused = pictures - since >= tour;              // the doors of the game open only without menus
        if (pictures - since >= tour + 60 && !interfaceOn && !gamePause) {
            since = pictures;
            randomPaused = false;
            static const char *from = getenv("TOUR_FROM");          // starts there
            do {
                if (++number >= actLevelCount[act])
                    number = 0, act++;
            } while (act < actCount && (from ? strcmp(allActs[act][number].name, from) != 0 : !strcmp(allActs[act][number].name, "gameComplete")));
            from = nullptr;
            printf("tour: %ld pictures, %d bytes used, largest free piece %d\n", pictures, memTotalAllocations(), memBiggestFreeBlock());
            if (getenv("HEAP"))
                memDumpHeap();
            if (act >= actCount)
                lastPicture = pictures;
            else
                printf("tour: act %d, %s\n", act + 1, allActs[act][number].name), newLevel(entrance(allActs[act][number].name).data());
            fflush(stdout);
        }
    }
    if (const char *e = getenv("ENDING"); e && pictures == atol(e)) {             // as when the last enemy has fallen (main/innoruukrun.cpp)
        scriptSetGameState((char *)"whichAct", -2);
        newLevel((char *)"actintro");
    }
    if (pictures == besidePicture) {
        static Spot spot;
        static bool found;
        found = false;
        visitObjects([](const ObjectSeen *o) {
            if (!found && strstr(o->type, beside))
                spot = {o->pos[0] + 40, o->pos[1], o->pos[2], 100, short(0x8000)}, found = true;
        });
        printf(found ? "beside %s at %.0f %.0f\n" : "no %s here\n", beside, double(spot.x), double(spot.y));
        if (found)
            movePlayer(&spot);
    }
    if (pictures == lastPicture) {
        if (!shot.empty())
            save(shot);
        leave(0);
    }
}

// SDL asks for sound from a thread of its own
void SDLCALL sound(void *, SDL_AudioStream *to, int more, int)
{
    int16_t samples[2 * 512];
    for (int frames = more / 4; frames > 0; frames -= 512) {
        const int n = std::min(frames, 512);
        soundRender(samples, n);
        SDL_PutAudioStreamData(to, samples, n * 4);
    }
}

std::string settings() { char *p = SDL_GetPrefPath("", "Champions of Norrath"); std::string s = p ? p : "./"; SDL_free(p); return s; }


void parsePresses(const char *text)
{
    for (const char *p = text; *p;) {
        long from = 0, length = 4;
        char name[32] = "";
        int used = 0;
        if (sscanf(p, " %ld %31[a-z0-9]%n", &from, name, &used) < 2)
            break;
        p += used;
        int pad = 0;                                            // "cross2": on the second of the controllers that only tests have; "plug2", "pull2"
        if (const size_t l = strlen(name); l > 1 && !names.count(name) && name[l - 1] >= '1' && name[l - 1] <= '4')
            pad = name[l - 1] - '0', name[l - 1] = 0;
        if (sscanf(p, " %ld%n", &length, &used) == 1)
            p += used;
        auto n = names.find(name);
        if (n == names.end())
            fprintf(stderr, "no button \"%s\"\n", name);
        else
            presses.push_back({from, from + length, n->second, pad});
        while (*p == ',' || *p == ' ')
            p++;
    }
}
}  // namespace

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IOLBF, 0);
    std::string level, saves, record;
    int w = 1440, h = 1080;
    bool full = false, startFirst = false;
    std::vector<char *> rest = {argv[0]};
    arguments = {argv[0]};
    for (int i = 1; i < argc; i++) {
        const std::string a = argv[i];
        const char *next = i + 1 < argc ? argv[i + 1] : "";
        int given = i;
        if (a == "--height") lines = atoi(next), i++;
        else if (a == "--rate") rate = atoi(next), i++;
        else if (a == "--time") timeOf = float(atof(next)), i++;
        else if (a == "--shape") {
            float w = 4, h = 3;
            sscanf(next, "%f:%f", &w, &h);
            shape = std::clamp(w / std::max(h, 1.0f), 4.0f / 3, 2.4f), i++;
        }
        else if (a == "--window") sscanf(next, "%dx%d", &w, &h), i++;
        else if (a == "--full") full = true;
        else if (a == "--start") startFirst = true;
        else if (a == "--level") level = next, i++;
        else if (a == "--players") host_players = std::clamp(atoi(next), 1, 4), i++;
        else if (a == "--race") host_race = atoi(next), i++;
        else if (a == "--beside") sscanf(next, "%ld %63s", &besidePicture, beside), i++;
        else if (a == "--tour") tour = atol(next), i++;
        else if (a == "--random") randomSeed = unsigned(atoi(next)), i++;
        else if (a == "--frames") lastPicture = atol(next), i++;
        else if (a == "--shot") shot = next, i++;
        else if (a == "--also") {
            for (const char *p = next; *p; p += *p == ',') {
                char *end;
                also.push_back(strtol(p, &end, 10));
                if (end == p)
                    break;
                p = end;
            }
            i++;
        }
        else if (a == "--press") parsePresses(next), i++;
        else if (a == "--fast") fast = true;
        else if (a == "--hidden") hidden = true;
        else if (a == "--saves") saves = next, i++;
        else if (a == "--sound") record = next, i++;
        else if (a[0] == '-') rest.push_back(argv[i]);      // the game knows some of its own
        else {
            image = a;
            continue;
        }
        for (; given <= i && given < argc; given++)
            arguments.push_back(argv[given]);
    }
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");          // whether the window is in front is not always known rightly
    const bool pretends = std::any_of(presses.begin(), presses.end(), [](const Press &p) { return p.pad; });
    if (!SDL_Init(SDL_INIT_VIDEO | (hidden && !pretends ? 0 : SDL_INIT_GAMEPAD) | SDL_INIT_AUDIO))
        return fprintf(stderr, "SDL: %s\n", SDL_GetError()), 1;
    window = SDL_CreateWindow("Champions of Norrath", w, h, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (full ? SDL_WINDOW_FULLSCREEN : 0) | (hidden ? SDL_WINDOW_HIDDEN : 0));
    if (!window)
        return fprintf(stderr, "no window: %s\n", SDL_GetError()), 1;

    const std::string folder = saves.empty() ? settings() : "";
    ownFolder = !saves.empty() ? saves + "/" : folder;       // who names a folder gets choices of its own, too, and nothing is written elsewhere
    SDL_CreateDirectory(ownFolder.c_str());
    remembered = ownFolder + "disc.txt";
    settingsLoad(ownFolder + "settings.txt");
    int found = 0;                                           // those that are there already come before the keyboard, when that is a player of its own
    if (SDL_JoystickID *ids = SDL_GetGamepads(&found)) {
        for (int i = 0; i < found; i++)
            sit(ids[i]);
        SDL_free(ids);
    }
    noted = fopen((ownFolder + "log.txt").c_str(), "w");
    if (noted && !hidden && !isatty(2))         // started without a terminal: where a crash happened goes there, too
        dup2(fileno(noted), 2);
    if (full)
        chosenSettings.screen = 1;
    else
        SDL_SetWindowFullscreen(window, chosenSettings.screen == 1);
    cards = saves.empty() ? folder + "memory card" : saves;
    SDL_CreateDirectory(cards.c_str());
    int pw = 0, ph = 0;
    SDL_GetWindowSizeInPixels(window, &pw, &ph);
    const int height = pictureLines(ph);
    std::string problem;
    gpu = render::Gpu::open(window, pictureWidth(pw, ph, height), height, &problem);
    if (!gpu)
        return fprintf(stderr, "%s\n", problem.c_str()), 1;
    const bool named = !image.empty();          // on the command line: straight into the game
    if (!named) {
        std::ifstream in(remembered);
        std::getline(in, image);
    }
    lookAt(image);
    if (startFirst || !about.good || (!named && (chosenSettings.start || SDL_GetModState() & SDL_KMOD_SHIFT))) {
        title.on = true;
        menuOpen(true, about.good ? 0 : 1);
        titlePicture();
        while (!about.good || (!level.empty() && (!title.plays || title.dark < 1)))     // without a disc nothing can begin; a level of its own needs none behind the menu
            titleWait();
        if (!level.empty())
            title.on = false, gpu->night = render::Gpu::Night();
        else
            host.loads = titleLoads, host_title = titleLevel;
    }
    data::function = gameFunction;
    if (!data::load(disc::whole("SLUS_205.65"))) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Champions of Norrath", ("This is not the American disc of the game (SLUS-20565): " + data::problems[0]).c_str(), window);
        return 1;
    }
    soundLibrary(disc::whole("BG/0MOD/LIBSD.IRX"));
    titlePicture();
    remember();

    gpu->memory = [](uint32_t a) { return a ? (uint8_t *)gameMemory + a : nullptr; };

    host.on = true;
    host.blank = blank, host.pad = pad, host.rumble = rumble, host.show = show, host.seconds = seconds, host.saves = cards.c_str();
    drawingSent = [](int channel, const void *data, int quadwords) { gpu->sent(channel, uint32_t((const char *)data - gameMemory), quadwords); };
    gpu->changingFrom = uint32_t(packetBuffer - gameMemory), gpu->changingTo = gpu->changingFrom + 2 * 0x445C0;
    drawingLists = [] {
        Own own;
        if (title.level == Title::SHOWN)
            titleFlames(), onlyLevel();
        static std::vector<ps2::Record> records;
        records.clear();
        RecordSeen r;
        for (int i = 0; seeRecord(i, &r); i++)
            records.push_back({r.tag, r.flags, r.texture, r.list});
        DrawState s;
        seeDrawing(&s);
        static bool before = false;                 // the list was made in the turn before: what the loading screen used may be gone by now
        gpu->resident = coreLoadingScreenRunning || before;
        before = coreLoadingScreenRunning;
        const uint8_t *vectors = (const uint8_t *)devicePlace(0x1100C000);
        if (title.on && title.level == Title::SHOWN && !title.ready) {      // most textures are new, which takes a while: in pieces, and the menu goes on. The night covers what is missing
            std::vector<ps2::Record> some;
            for (size_t i = 0; i < records.size(); i += 8) {
                some.assign(records.begin() + long(i), records.begin() + long(std::min(i + 8, records.size())));
                gpu->draw(some, vectors, s.texturePlace);
                titlePicture();
            }
        } else
            gpu->draw(records, vectors, s.texturePlace);
    };
    drawingShown = show;
    if (getenv("VIEWS")) {                      // views for tests: lines "eye x y z, target x y z", 60 pictures each from picture 300 on
        static std::vector<std::array<float, 6>> views;
        std::ifstream in(getenv("VIEWS"));
        for (std::array<float, 6> v; in >> v[0] >> v[1] >> v[2] >> v[3] >> v[4] >> v[5];)
            views.push_back(v);
        host_view = [](float *eye, float *toward) {
            const long n = pictures < 300 ? 0 : (pictures - 300) / 60;
            if (pictures < 260 || n >= long(views.size()))
                return false;
            const auto &v = views[size_t(n)];
            const float dx = v[3] - v[0], dy = v[4] - v[1], dz = v[5] - v[2], l = std::sqrt(dx * dx + dy * dy + dz * dz);
            eye[0] = v[0], eye[1] = v[1], eye[2] = v[2], toward[0] = dx / l, toward[1] = dy / l, toward[2] = dz / l;
            hudNoDraw = 1;
            return true;
        };
    }
    if (getenv("WRITE_OBJECTS"))                // with WRITE_TEXTURES: without those of the ground and the walls
        gpu->unwritten = [](const uint8_t *t) { return ofTheGround(t); };
    if (getenv("FLY")) {                        // over the whole level, as high as this says, 16 pictures at every place, straight down and aslant; with WRITE_TEXTURES it collects them
        static const float high = float(atof(getenv("FLY")));
        host_view = [](float *eye, float *toward) {
            static long begun = 0;
            if (pictures < 700 || coreLoadingScreenRunning)
                return false;
            if (!begun) {
                int cells;
                long bytes;
                flightSize(&cells, &bytes);
                printf("%d cells, %ld bytes of textures\n", cells, bytes);
            }
            begun = begun ? begun : pictures;
            const long n = (pictures - begun) / 16;
            if (!flight(n / 2, 4, eye)) {
                printf("flown over %ld places in %ld pictures\n", n / 2, pictures - begun);
                leave(0);
            }
            hudNoDraw = 1;
            eye[1] -= n % 2 ? high * 0.8f : high * 0.05f, eye[2] += high;
            const float y = n % 2 ? 0.625f : 0.05f, l = std::sqrt(y * y + 1);
            toward[0] = 0, toward[1] = y / l, toward[2] = -1 / l;
            return true;
        };
    }
    std::thread(showLater).detach();
    if (!level.empty()) {
        level = entrance(level);
        host_level = level.c_str();
        playerSelectExitMessage = textNone;                 // the main menu sets it, which is left out here
    }
    if (!record.empty())
        recording = fopen(record.c_str(), "wb");        // pictures and sound in step, for tests
    else if (!hidden) {
        const SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, 48000};
        SDL_AudioStream *s = speaker = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, sound, nullptr);
        if (s)
            SDL_ResumeAudioStreamDevice(s);
        else
            fprintf(stderr, "no sound: %s\n", SDL_GetError());
    }
    PS2Numbers numbers;
    gameMain(int(rest.size()), rest.data());
    leave(0);
}
