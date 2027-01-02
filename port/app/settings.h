// What a player can choose, kept in settings.txt in the program's folder, and the program's own menu: the screen before the game starts (the disc, the settings, the saved games), and the
// settings once more over the running game (F1, or both sticks pressed).
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct Settings {
    int screen = 0;             // 0 a window, 1 the whole screen
    int lines = 0;              // of the picture: 0 as many as the window has, 1 twice as many (smoother edges), else the number
    int wide = 1;               // 0 always 4:3, 1 the window's shape
    int rate = 0;               // pictures a second: 0 as many as the display shows, 60 only the game's own
    int smooth = 1;             // the textures of the interface: 0 as on the PS2, 1 smooth
    int shadows = 1;            // 0 as on the PS2 (128 x 128), 1 fine
    int edges = 1;              // of everything that is drawn: 0 jagged as on the PS2, 1 smooth
    int textures = 1;           // the player's own textures, when there are some
    int balance = 0;            // 0 as on the PS2, 1 the port's own: stamina, intelligence, spells, the summoned skeleton
    int camera = 100;           // its distance in percent
    int blur = 1;               // the trails that some blows and changes of scene leave
    int rumble = 1;
    int keys = 0;               // the keyboard: 0 plays with the first player, 1 is a player of its own
    int volume = 100;
    int meter = 0;              // how fast everything goes, in the corner (F3)
    int start = 1;              // the screen before the game: 0 straight into the game
};
extern Settings chosenSettings;

void settingsLoad(const std::string &file);             // and keeps the name for saving
void settingsSave();            // after a change from elsewhere
bool settingsChanged();         // since it was asked last

struct MenuInput {
    bool up = false, down = false, left = false, right = false, choose = false, back = false, previous = false, next = false;     // pressed just now
    float x = -1, y = -1;       // the mouse, in pixels of the picture; below 0: it has not moved
    bool click = false;
    bool any() const { return up || down || left || right || choose || back || previous || next || click || x >= 0; }
};
struct MenuRow { std::string name, value, about;         // value: CHECKED, UNCHECKED and PARTLY are shown as a box
    static constexpr const char *CHECKED = "[x]", *UNCHECKED = "[ ]", *PARTLY = "[-]";
    bool operator==(const MenuRow &) const = default; };
struct MenuPage { std::string name; std::vector<MenuRow> rows; bool operator==(const MenuPage &) const = default; };
struct MenuAbout {              // what the first page tells
    std::string disc;           // the name of the image's file; empty: none chosen yet
    std::string says;           // what is wrong with it, or what it is
    bool good = false;
    std::string saves;          // about the saved games
    std::string controllers;
    int rate = 0;               // pictures a second of the display that the window is on; 0: not known
    std::string lastSaved = {};      // when the last game was saved, in a few words ("today, 09:38"); empty: `saves` is shown instead
    std::string complaint;      // about a file that was just chosen and is not it; the disc in use stays
    std::vector<MenuRow> saved = {};    // the saved games, for the start screen's "Edit Character"
    bool canSave = false;       // the pages in `more` have a line that saves the game
    std::string told;           // what came of it
    std::vector<MenuPage> more = {};    // the pages of a GameMenu: what is changed there is for the program to do (MenuWish::CHANGE)
    bool operator==(const MenuAbout &) const = default;
};
enum class GameMenu { CHARACTER, WARP, STORY };         // the menus over the running game that are not the settings: their pages are MenuAbout::more
enum class MenuWish { NOTHING, PLAY, DISC, FOLDER, QUIT, CLOSED, CHANGE, EDIT, SAVE, OTHER };      // EDIT: the saved game menuChange().row was chosen; OTHER: another menu over the running game, as with the button (menuChange().by: 0 Triangle, 1 Square)
struct MenuChange { int page = 0, row = 0, by = 0; };       // by: -1 left, 1 right, 0 the button
MenuChange menuChange();        // the last one

void menuOpen(bool beforeGame, int line = 0);      // line: of the first page, 1 is the disc's
void menuOpenEditor(GameMenu which = GameMenu::CHARACTER, int page = 0);         // it closes when its pages are gone
bool menuIsEditor();            // any of them
GameMenu menuWhich();
void menuClose();
bool menuIsOpen();
MenuWish menuInput(const MenuInput &in, const MenuAbout &about);
// Where the chosen line's light is, in pixels of the last picture; false: there is none. Before the game the picture leaves the place free for the renderer's (Gpu::Night::glowX);
// over the running game, where there is no such light, it has a small one of its own.
bool menuLight(float &x, float &y);
// The open menu as a picture of that size, with transparency over the game or the night; `fresh`: it is another one than the last time
const std::vector<uint8_t> &menuPicture(int width, int height, const MenuAbout &about, bool &fresh);
struct MenuText { std::string text; float x, y, width, height; };
const std::vector<MenuText> &menuTexts();          // what stands where in the last picture, for tests
const std::vector<MenuText> &menuVines();          // and the lines under what is chosen
