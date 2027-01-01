// Controllers and keyboard: who plays with what, and what is held down.
#include "app.h"
#include "settings.h"
#include "touch.h"
#include "../platform/host.h"

#include <algorithm>
#include <cstring>

namespace app {
// A controller keeps its player: when it drops out, its seat waits for it, or for the next one that is connected, and nobody else moves.
struct Seat { SDL_Gamepad *pad = nullptr; SDL_GUID kind = {}; std::string serial; bool lost = false; };       // lost: its controller went away while it played
static Seat seats[4];
static int keysSeat = 0;                           // the keyboard's player; -1: four controllers are there, and it does not share
unsigned blocked[4];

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

void sitAll()
{
    int found = 0;
    if (SDL_JoystickID *ids = SDL_GetGamepads(&found)) {
        for (int i = 0; i < found; i++)
            sit(ids[i]);
        SDL_free(ids);
    }
}

void stand(SDL_JoystickID id)
{
    for (Seat &s : seats)
        if (s.pad && SDL_GetGamepadID(s.pad) == id) {
            note("player %d's controller is gone", int(&s - seats) + 1);
            SDL_CloseGamepad(s.pad);
            s.pad = nullptr, s.lost = true;
        }
}

bool besideKeys(SDL_JoystickID id) { return keysSeat < 0 || (seats[keysSeat].pad && SDL_GetGamepadID(seats[keysSeat].pad) == id); }

void keysAreUsed()
{
    if (keysSeat >= 0)
        seats[keysSeat].lost = false;
}

// What is held down by controller, keyboard and tests; axes: right x, y, left x, y
static unsigned buttonsOf(int player, float *axes)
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
        b |= testButtons(player, true, axes) | touchHeld(axes);
        const float x = float(k[SDL_SCANCODE_D] || b & WALK_RIGHT) - float(k[SDL_SCANCODE_A] || b & WALK_LEFT), y = float(k[SDL_SCANCODE_S] || b & WALK_DOWN) - float(k[SDL_SCANCODE_W] || b & WALK_UP);
        const float both = x != 0 && y != 0 ? 0.7071f : 1;
        if (x != 0 || y != 0)
            axes[2] = x * both, axes[3] = y * both;
        const float cx = float(k[SDL_SCANCODE_H]) - float(k[SDL_SCANCODE_F]), cy = float(k[SDL_SCANCODE_G]) - float(k[SDL_SCANCODE_T]);
        if (cx != 0 || cy != 0)
            axes[0] = cx, axes[1] = cy;
    }
    return b | testButtons(player, false, axes);
}

unsigned shortcuts = 0;
// Select and then Triangle or Start, by the same player, are for the program. So the game gets a Select that is pressed alone when it is let go; with another button held before (a gate scroll) it is the game's at once
static unsigned withoutShortcuts(int player, unsigned b, bool menu)
{
    static struct { unsigned last = 0; bool waits = false, used = false; int tap = 0; } all[4];
    auto &w = all[player & 3];
    const unsigned fresh = b & ~w.last, ours = TRIANGLE | START;
    w.last = b;
    if (menu)
        w.used = true, w.tap = 0;
    if (fresh & SELECT && !(b & ~SELECT & ~(fresh & ours)))
        w.waits = true, w.used = menu;
    if (w.waits && b & SELECT) {
        if (!menu && fresh & ours)
            shortcuts |= fresh & ours, blocked[player & 3] |= fresh & ours, w.used = true;
        return b & ~(SELECT | ours);
    }
    if (w.waits && !w.used && !b)
        w.tap = 4;                              // reads of the game, which looks for the change. Not with a button that came later: with Square it would be a gate scroll
    w.waits = false;
    return w.tap ? w.tap--, b | SELECT : b;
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
    b = withoutShortcuts(player, b, menuIsOpen() || title.on);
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

unsigned held(float (&stick)[2])
{
    unsigned b = 0;
    stick[0] = stick[1] = 0;
    for (int p = 0; p < 4; p++) {
        float axes[4] = {};
        if (p != keysSeat && !seats[p].pad)
            continue;
        b |= buttonsOf(p, axes);
        for (int i = 0; i < 2; i++)
            if (std::abs(axes[2 + i]) > std::abs(stick[i]))
                stick[i] = axes[2 + i];
    }
    return b;
}

// For the first page: what is connected, and how many of them
int padNames(std::string &all)
{
    all.clear();
    const int there = int(std::count_if(seats, seats + 4, [](const Seat &s) { return s.pad; }));
    const bool several = there > 1 || (there && chosenSettings.keys);           // then with the players' numbers
    for (int p = 0; p < 4; p++) {
        const bool keys = chosenSettings.keys && keysSeat == p;
        if (!seats[p].pad && !(keys && there))
            continue;
        const char *name = keys ? "Keyboard" : SDL_GetGamepadName(seats[p].pad);
        all += (all.empty() ? "" : ", ") + (several ? std::to_string(p + 1) + " " : "") + (name ? name : "Controller");
    }
    return there;
}
}  // namespace app
