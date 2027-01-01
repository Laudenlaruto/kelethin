// What only tests use: buttons that nobody presses, controllers that are not there, somebody who tries everything, other views, and what is printed about a picture.
// docs/testing.md shows how to run them; the options are listed at the top of main.cpp.
#include "app.h"
#include "../platform/host.h"
#include "../playtest/playtest.h"
#include "../reference/start.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>

extern char coreLoadingScreenRunning;
struct ActLevel { char *name; int size; };
extern ActLevel *allActs[];
extern int actLevelCount[], actCount, cheatInvulnerability;
extern char levelName[];
void newLevel(char *name);
void memDumpHeap();
void scriptSetGameState(char *name, int value);
extern char hudNoDraw;
extern char interfaceOn, texturesAreLoading, texturesAreDecompressing;
extern volatile int decodeQHead, decodeQTail;
extern int frameNm, nmPlayers, gameDifficulty;
extern float worldDifficulty;
extern int gamePause;
int memBiggestFreeBlock(), memTotalAllocations();

namespace app {
long titleUntil = getenv("TITLE_UNTIL") ? atol(getenv("TITLE_UNTIL")) : 0;
long tour = 0;                              // --tour
long besidePicture = -1;                    // --beside
char beside[64];
static bool randomPaused = false;
unsigned randomSeed = 0;                    // --random: somebody who tries everything

struct Press { long from, to; unsigned buttons; int pad; };      // pad: 1 to 4, a controller that only tests have; 0 the keyboard
enum { PLUG = 1 << 24, PULL = 1 << 25, F2 = 1 << 26, F4 = 1 << 27 };                        // that controller is connected, disconnected
static std::vector<Press> presses;
static const std::map<std::string, unsigned> names = {{"l2", L2}, {"r2", R2}, {"l1", L1}, {"r1", R1}, {"triangle", TRIANGLE}, {"circle", CIRCLE}, {"cross", CROSS}, {"square", SQUARE}, {"select", SELECT},
                                               {"l3", L3}, {"r3", R3}, {"start", START}, {"up", UP}, {"right", RIGHT}, {"down", DOWN}, {"left", LEFT},
                                               {"walkup", WALK_UP}, {"walkdown", WALK_DOWN}, {"walkleft", WALK_LEFT}, {"walkright", WALK_RIGHT}, {"plug", PLUG}, {"pull", PULL}, {"f2", F2}, {"f4", F4}};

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
bool pretends() { return std::any_of(presses.begin(), presses.end(), [](const Press &p) { return p.pad; }); }

void pretend()                              // the controllers that only tests have (--press "100 plug2, 200 cross2")
{
    static SDL_JoystickID ids[5] = {};
    static SDL_Joystick *pads[5] = {};
    static long last = -1;
    for (const Press &p : presses)
        if (p.buttons & (F2 | F4) && pictures == p.from && pictures != last) {
            SDL_Event e = {};
            e.type = SDL_EVENT_KEY_DOWN, e.key.key = p.buttons & F2 ? SDLK_F2 : SDLK_F4;
            SDL_PushEvent(&e);
        }
    last = pictures;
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
        SDL_SetJoystickVirtualAxis(pads[n], SDL_GAMEPAD_AXIS_LEFTX, b & WALK_RIGHT ? 32767 : b & WALK_LEFT ? -32767 : 0);
        SDL_SetJoystickVirtualAxis(pads[n], SDL_GAMEPAD_AXIS_LEFTY, b & WALK_DOWN ? 32767 : b & WALK_UP ? -32767 : 0);
    }
}

// Walks about, hits, casts, opens and leaves every menu
static void anything(int player, unsigned &b, float *axes)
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

unsigned testButtons(int player, bool keys, float *axes)
{
    unsigned b = 0;
    if (keys) {
        for (const Press &p : presses)
            if (!p.pad && p.buttons < PLUG && !(title.on && titleUntil) && pictures >= p.from && pictures < p.to)
                b |= p.buttons;
        return b;
    }
    static const long randomFrom = getenv("RANDOM_FROM") ? atol(getenv("RANDOM_FROM")) : 0;       // first the buttons of --press, to load a game
    if (randomSeed && pictures >= randomFrom)
        anything(player, b, axes);
    return b;
}

// The first entrance of a level, where there are some: "khathuun_katone"
std::string entrance(const std::string &level)
{
    for (int i = 0; const char *n = levelInTable(i); i++)
        if (level.find('_') == std::string::npos && std::string(n).substr(0, level.size() + 1) == level + "_")
            return n;
    return level;
}

void testLate()
{
    if (static const double late = getenv("LATE") ? atof(getenv("LATE")) / 1000 : 0; late > 0) {        // for tests: every picture that came later than so many milliseconds after the one before
        static double last = 0;
        if (const double now = seconds(); last && now - last > late)
            printf("late: picture %ld after %.0f ms\n", pictures, (now - last) * 1000);
        last = seconds();
    }
}

void testPicture()
{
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

void testViews()
{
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
}
}  // namespace app
