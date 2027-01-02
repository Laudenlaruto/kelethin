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
#include "app.h"
#include "character.h"
#include "../render/programs.h"
#include "warp.h"
#include "story.h"
#include "saves.h"
#include "settings.h"
#include "touch.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <array>
#include <atomic>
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
extern char levelName[], packetBuffer[];
extern char hudNoDraw;
extern char interfaceOn, texturesAreLoading, texturesAreDecompressing;
extern volatile int decodeQHead, decodeQTail;
extern int frameNm, drawFrameNm, nmPlayers, gameDifficulty;
extern unsigned short *playerSelectExitMessage;

namespace app {
std::unique_ptr<render::Gpu> gpu;
long pictures = 0, lastPicture = -1;
std::string shot;
std::vector<long> also;
bool fast = false, hidden = false;
FILE *noted = nullptr;
Title title;
}
using namespace app;

namespace {
SDL_Window *window;
int lines = 0;                              // --height
int rate = 0;                               // --rate: pictures a second, 0: as many as the display shows
float timeOf = 1;                           // --time
float shape = 0;                            // --shape: width by height; 0: the window's
FILE *recording = nullptr;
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


std::string attempt;                        // the file that says that the level behind the start screen is being tried

}  // namespace
void app::save(const std::string &shot)
{
    const auto turn = drawing();
    const std::vector<uint8_t> p = gpu->screen(gpu->width(), gpu->height());
    if (!ps2::png(shot.c_str(), p, gpu->width(), gpu->height()))
        fprintf(stderr, "%s cannot be written\n", shot.c_str());
}
[[noreturn]] void app::leave(int code)
{
    if (!attempt.empty())
        remove(attempt.c_str());
    drawing().release();                    // for good
    gpu.reset();
    SDL_Quit();
    fflush(nullptr);
    _Exit(code);                            // the game never ends by itself, and its threads sleep for ever
}
namespace {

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

std::string chosen;
std::atomic<bool> asked = false;              // the dialog may answer from another thread
void picked(void *, const char *const *files, int)
{
    if (files && files[0])
        chosen = files[0];
    asked = true;
}

MenuInput mouse;                            // since the last turn
bool menuKey = false, editorKey = false, warpKey = false;        // F1, F2, F4 was pressed
std::vector<SavedGame> saved;               // what the start screen offers to edit
std::string edited;                         // the file of the one that was chosen, as long as the editor may save it
bool editorWaits = false;                   // until its level is there

// The buttons on a touch screen: on a phone from the start, elsewhere from the first touch on, and until somebody takes a controller
#ifdef __ANDROID__
bool touchShown = true;
#else
bool touchShown = false;
#endif
void touchTurn(int w, int h)                // while nobody else draws
{
    static int made = 0;
    gpu->sprites.clear();
    if (!touchShown || menuIsOpen())
        return touchClear();
    SDL_Rect free = {0, 0, 0, 0};
    const float d = SDL_GetWindowPixelDensity(window);
    SDL_GetWindowSafeArea(window, &free);
    const int left = int(float(free.x) * d);       // above and below Android keeps room for its own gestures, which the buttons do not mind
    touchRoom({w, h, left, std::max(0, w - left - int(float(free.w) * d))});
    if (made != touchSize()) {
        std::vector<std::vector<uint8_t>> all;
        for (Canvas &c : touchPictures())
            all.push_back(std::move(c.pixels));
        gpu->spritePictures(all, made = touchSize());
    }
    for (const TouchSprite &s : touchSprites())
        gpu->sprites.push_back({s.picture, s.x, s.y, s.size});
}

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
                if (!command && !(e.key.key >= SDLK_F1 && e.key.key <= SDLK_F12))
                    keysAreUsed();
                if (e.key.key == SDLK_F1 || e.key.key == SDLK_AC_BACK || (command && e.key.key == SDLK_COMMA))
                    menuKey = true;
                if (e.key.key == SDLK_F2 || (command && e.key.key == SDLK_E))
                    editorKey = true;
                if (e.key.key == SDLK_F4 || (command && e.key.key == SDLK_T))
                    warpKey = true;
                if (e.key.key == SDLK_F3)
                    chosenSettings.meter = !chosenSettings.meter, settingsSave();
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
        case SDL_EVENT_FINGER_DOWN:
        case SDL_EVENT_FINGER_MOTION:
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED: {
            int w = 0, h = 0;
            if (SDL_GetTouchDeviceType(e.tfinger.touchID) != SDL_TOUCH_DEVICE_DIRECT || menuIsOpen() || !SDL_GetWindowSizeInPixels(window, &w, &h))       // (the Mac's trackpad); menus take the finger as a mouse
                break;
            if (e.type == SDL_EVENT_FINGER_DOWN) {
                keysAreUsed();
                if (!std::exchange(touchShown, true))       // it only brings them back: nobody aims at what cannot be seen
                    break;
            }
            touchFinger(e.tfinger.fingerID, e.type == SDL_EVENT_FINGER_DOWN ? Finger::DOWN : e.type == SDL_EVENT_FINGER_MOTION ? Finger::MOVES : Finger::UP, e.tfinger.x * float(w), e.tfinger.y * float(h));
            break;
        }
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            if (besideKeys(e.gbutton.which))        // who plays with that does not want them in the picture
                touchShown = false, touchClear();
            if (static int first = 3; first > 0)
                first--, note("controller button %s", SDL_GetGamepadStringForButton(SDL_GamepadButton(e.gbutton.button)));
            break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED: note("%s", "the window is in front"); break;
        case SDL_EVENT_WINDOW_FOCUS_LOST: note("%s", "the window is behind"); break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            stand(e.gdevice.which);
#ifdef __ANDROID__
            touchShown = true;
#endif
            break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            if (e.window.data1 > 0 && e.window.data2 > 0)
                pictureSize(e.window.data1, e.window.data2);
            break;
        }
}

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
        gpu->present(later.look), meterShown(later.each);
        if (++later.next > later.each)
            later.woken.notify_all();
    }
}

// How many pictures are shown for each of the game's
int picturesEach()
{
#ifdef __ANDROID__
    return 1;           // shortcut: the others come from a second thread (showLater), where Android may take the window away at any moment; worth a change when a phone has time left
#endif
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
MenuAbout about;
std::string cards;                          // the folder that stands for the memory card
unsigned short textNone[1];

void screenSize(int &w, int &h)
{
    w = gpu->width(), h = gpu->height();
    if (!hidden)
        SDL_GetWindowSizeInPixels(window, &w, &h);
}

void openGameMenu(GameMenu which)
{
    menuOpenEditor(which, which == GameMenu::CHARACTER ? 0 : warpAct()), editorWaits = false;
}

const char *const SAVE_TEXT = "Saves the game where it stands now. The one from before is kept in the folder \u201Cbefore editing\u201D beside your saved games.";
// Once a picture: what the menu is told, and what it shows
MenuWish menuTurn()
{
    static unsigned held = 0;
    static double again = 0;                // when a direction that is held counts once more
    static bool was = false;
    float stick[2];
    unsigned b = app::held(stick);
    b |= (stick[1] < -0.6f ? UP : 0) | (stick[1] > 0.6f ? DOWN : 0) | (stick[0] < -0.6f ? LEFT : 0) | (stick[0] > 0.6f ? RIGHT : 0);
    const unsigned arrows = UP | DOWN | LEFT | RIGHT;
    unsigned fresh = b & ~held;
    if (fresh & arrows)
        again = seconds() + 0.4;
    else if (b & arrows && seconds() > again)
        fresh |= b & arrows, again = seconds() + 0.1;
    const bool both = (b & (L3 | R3)) == (L3 | R3) && b != held && fresh & (L3 | R3);
    held = b;
    const unsigned shortcut = std::exchange(shortcuts, 0);
    const bool toggle = std::exchange(menuKey, false) || both || shortcut & START;
    MenuInput in = std::exchange(mouse, MenuInput());
    MenuWish wish = MenuWish::NOTHING;
    const bool edit = std::exchange(editorKey, false), warp = std::exchange(warpKey, false) || shortcut & TRIANGLE;
    static unsigned tapped = 0;             // the same by mouse or finger, in the turn before
    const unsigned way = menuIsOpen() ? (fresh | tapped) & (TRIANGLE | SQUARE) : 0;       // from any menu over the game to the others
    tapped = 0;
    if ((way || ((edit || warp) && !menuIsOpen())) && host.on && !title.on && characterOpens(0)) {
        const bool fromWarp = way & TRIANGLE && menuIsEditor() && menuWhich() == GameMenu::WARP;
        openGameMenu(fromWarp ? GameMenu::STORY : way & TRIANGLE || (!way && warp) ? GameMenu::WARP : GameMenu::CHARACTER);
    }
    else if (toggle && host.on && !title.on) {
        if (menuIsOpen())
            menuClose(), wish = MenuWish::CLOSED;
        else
            menuOpen(false);
    } else if (editorWaits && !title.on && !menuIsOpen() && characterOpens(0)) {
        openGameMenu(GameMenu::CHARACTER);
    } else if (menuIsOpen()) {
        in.up = fresh & UP, in.down = fresh & DOWN, in.left = fresh & LEFT, in.right = fresh & RIGHT, in.choose = fresh & (b & SELECT ? CROSS : CROSS | START), in.back = fresh & CIRCLE || toggle, in.previous = fresh & L1, in.next = fresh & R1;
        wish = menuInput(in, about);
        if (const MenuChange c = menuChange(); wish != MenuWish::CHANGE)
            ;
        else if (menuWhich() == GameMenu::WARP) {
            if (warpChange(c.page, c.row, c.by))
                menuClose(), wish = MenuWish::CLOSED;
        } else if (menuWhich() == GameMenu::STORY)
            storyChange(c.page, c.row);
        else
            characterChange(c.page, c.row, c.by), about.told = SAVE_TEXT;
        if (wish == MenuWish::SAVE)
            characterSave();
        if (wish == MenuWish::OTHER)
            tapped = menuChange().by ? SQUARE : TRIANGLE;
    }
    about.more.clear(), about.canSave = !edited.empty() && !title.on;
    if (menuIsOpen()) {
        static const char *const names[] = {"Character", "Skills", "Equipment", "Magic", "Potions and gems"}, *const acts[] = {"Act 1", "Act 2", "Act 3", "Act 4", "Act 5"};
        static CharacterRow rows[20];
        for (int page = 0; page < int(std::size(names)) && menuIsEditor(); page++)
            if (const int n = (menuWhich() == GameMenu::WARP ? warpRows : menuWhich() == GameMenu::STORY ? storyRows : characterRows)(page, rows, 20)) {
                about.more.push_back({(menuWhich() == GameMenu::CHARACTER ? names : acts)[page], {}});
                for (int k = 0; k < n; k++)
                    about.more.back().rows.push_back({rows[k].name, rows[k].value, rows[k].about});
            }
        int w = 0, h = 0;
        bool another = false;
        screenSize(w, h);
        const SDL_DisplayMode *m = hidden ? nullptr : SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
        about.rate = m ? int(std::lround(m->refresh_rate)) : 0;
        const std::vector<uint8_t> &p = menuPicture(w, h, about, another);
        if (menuIsOpen() && (another || !was)) {
            static const bool bare = getenv("BARE");        // for tests: what is behind the menu
            const auto turn = drawing();
            bare ? gpu->overlay({}, 0, 0) : gpu->overlay(p, w, h);
        }
    }
    if (was && !menuIsOpen()) {                // also when its pages went away just now
        for (unsigned &x : blocked)
            x = ~0u;
        const auto turn = drawing();
        gpu->overlay({}, 0, 0);
    }
    if (was != menuIsOpen() && !hidden)
        menuIsOpen() ? SDL_ShowCursor() : SDL_HideCursor();
    static bool wasEditor = false;
    if (std::exchange(wasEditor, menuIsEditor()) && !wasEditor)
        edited.clear();                     // from now on he plays, and may load another one: saving is for the pillars
    was = menuIsOpen();
    return wish;
}

// Looks at an image of a disc and says what it is
void lookAt(const std::string &image)
{
    std::string name = image;
#ifdef __ANDROID__
    for (size_t i = 0; (i = name.find('%', i)) != std::string::npos && i + 2 < name.size(); i++)     // "content://.../raw%3A%2Fstorage%2FChampions.iso"
        name.replace(i, 3, 1, char(strtol(name.substr(i + 1, 2).c_str(), nullptr, 16)));
#endif
    about.disc = name.substr(name.find_last_of("/\\:") + 1), about.good = false;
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
        if (const std::string n = f.path().filename().string(); n[0] != '.' && n.find("_slot") != std::string::npos) {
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
    saved = savedGames(cards), about.saved.clear();
    for (const SavedGame &g : saved)
        about.saved.push_back({g.name, g.about, g.players > 1 ? "It was saved with " + std::to_string(g.players) + " players: connect as many controllers first. The keyboard is one, too, when it is a player of its own."
                                                             : "The game starts where this one was saved, and the menu opens."});
    about.saves = games ? std::to_string(games) + (games == 1 ? " saved game" : " saved games") + when : "None yet";
    if (!padNames(about.controllers))
#ifdef __ANDROID__
        about.controllers = "None. The buttons are on the screen";
#else
        about.controllers = "None. Keyboard: WASD to walk, Space, K, I and L for the buttons";
#endif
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
    static int balanced = 0;                // what the characters' health and mana were last worked out for
    if (balanced != host_balance && !title.on && characterBalance())
        balanced = host_balance;
    if (!settingsChanged())
        return;
    const Settings &s = chosenSettings;
    seatKeys();
    host_camera = float(s.camera) / 100;
    host_balance = s.balance;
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
#ifdef __ANDROID__
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Another disc", "Open the game again to play with this disc.", window);        // an app cannot start itself anew
    leave(0);
#endif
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
    if (image.rfind("content://", 0) == 0) {            // Android's name for a file that the player chose
        std::ofstream(remembered) << image << "\n";
        return;
    }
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
    case MenuWish::EDIT:
        if (const size_t n = size_t(menuChange().row); n < saved.size())
            edited = saved[n].file;
        [[fallthrough]];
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
#ifdef __ANDROID__
        complain("With a cable to a computer: Android/data/faydark.champions/files/memory card");      // no app may show another's folder
        break;
#endif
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
        SDL_DelayPrecise(Uint64((next - now) * 1e9)), meterSlept(seconds() - now);
}

void show(int fresh, int red, int green, int blue, bool black)
{
    Own own;
    render::Look look;
    testLate();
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
    const double from = seconds();
    auto turn = drawing();
    const double others = seconds() - from - gpu->waited;
    gpu->finish(each > 1 ? 1.0f / float(each) : timeOf);
    gpu->present(look), meterShown(each);
    int w = 0, h = 0;
    screenSize(w, h), meterTurn(w, h, others + gpu->waited), touchTurn(w, h);
    if (each > 1) {
        later.each = each, later.next = 2, later.look = look, later.from = tick;
        later.woken.notify_all();
    }
    turn.unlock();
    testPicture();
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

#ifdef __ANDROID__
// Where a computer can reach them by cable: the saved games, the player's own textures, the log
std::string settings() { const char *p = SDL_GetAndroidExternalStoragePath(); return std::string(p ? p : SDL_GetAndroidInternalStoragePath()) + "/"; }

int openAndroid(const char *name)
{
    if (strncmp(name, "content://", 10))
        return open(name, O_RDONLY);
    SDL_IOStream *s = SDL_IOFromFile(name, "rb");
    if (!s)
        return note("%s", SDL_GetError()), -1;
    const SDL_PropertiesID p = SDL_GetIOProperties(s);
    FILE *f = (FILE *)SDL_GetPointerProperty(p, SDL_PROP_IOSTREAM_STDIO_FILE_POINTER, nullptr);
    const int file = f ? fileno(f) : int(SDL_GetNumberProperty(p, SDL_PROP_IOSTREAM_FILE_DESCRIPTOR_NUMBER, -1)), mine = file < 0 ? -1 : dup(file);
    SDL_CloseIO(s);
    return mine;
}

// Android ends programs in the background without a word. That is no crash of the level behind the start screen.
bool SDLCALL goesAway(void *, SDL_Event *e)
{
    if (e->type == SDL_EVENT_WILL_ENTER_BACKGROUND && !ownFolder.empty())
        remove((ownFolder + "trying.txt").c_str());
    return true;
}
#else
std::string settings() { char *p = SDL_GetPrefPath("", "Champions of Norrath"); std::string s = p ? p : "./"; SDL_free(p); return s; }
#endif


}  // namespace

// Why the program cannot begin: who started it from a folder sees no terminal
static void sorry(const std::string &why)
{
    fprintf(stderr, "%s\n", why.c_str()), note("%s", why.c_str());
    if (!hidden)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Champions of Norrath", why.c_str(), window);
}

const char *levelEntrance(const char *level)
{
    static std::string first;
    return (first = entrance(level)).c_str();
}

void characterSaves(const char *slot, int size)
{
    Own own;
    about.told = writeSavedGame(edited, slot, size) ? "Saved. You can go on, or play." : "It could not be saved: there is no room, or the folder cannot be written. Nothing was changed.";
}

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
#ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");        // it opens the menu, and does not end the game
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_AddEventWatch(goesAway, nullptr);
    disc::opener = openAndroid;
    full = true;
#endif
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");          // whether the window is in front is not always known rightly
    if (!SDL_Init(SDL_INIT_VIDEO | (hidden && !pretends() ? 0 : SDL_INIT_GAMEPAD) | SDL_INIT_AUDIO))
        return fprintf(stderr, "SDL: %s\n", SDL_GetError()), 1;
    window = SDL_CreateWindow("Champions of Norrath", w, h, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (full ? SDL_WINDOW_FULLSCREEN : 0) | (hidden ? SDL_WINDOW_HIDDEN : 0));
    if (!window)
        return sorry(std::string("No window can be opened: ") + SDL_GetError()), 1;

    const std::string folder = saves.empty() ? settings() : "";
    ownFolder = !saves.empty() ? saves + "/" : folder;       // who names a folder gets choices of its own, too, and nothing is written elsewhere
    SDL_CreateDirectory(ownFolder.c_str());
    remembered = ownFolder + "disc.txt";
    settingsLoad(ownFolder + "settings.txt");
    sitAll();                                                // those that are there already come before the keyboard, when that is a player of its own
    noted = fopen((ownFolder + "log.txt").c_str(), "w");
    if (noted && !hidden && !isatty(2))         // started without a terminal: where a crash happened goes there, too
        dup2(fileno(noted), 2);
#ifdef __ANDROID__
    if (noted && argc > 1)                      // a test
        dup2(fileno(noted), 1);
#endif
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
        return sorry("The graphics card cannot be used (" + problem + "). The program needs Metal on a Mac, or a Vulkan driver."), 1;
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
        sorry("This is not the American disc of the game (SLUS-20565): " + data::problems[0]);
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
    render::reach = 2000;                           // a wider picture shows what the PS2 left out beside its own
    host_slot = [](char *to, int size) {
        Own own;
        static std::vector<char> slot;
        static bool given = false;
        if (title.on || given || edited.empty())            // (the level behind the start screen has a game loop, too)
            return false;
        if (slot.empty()) {
            slot.resize(0xB29C8);
            if (!readSavedGame(edited, slot.data(), int(slot.size())))
                return edited.clear(), slot.clear(), false;
        }
        if (!to)
            return true;
        memcpy(to, slot.data(), std::min(size_t(size), slot.size()));
        given = editorWaits = true, playerSelectExitMessage = textNone, about.told = SAVE_TEXT;
        return true;
    };
    testViews();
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
