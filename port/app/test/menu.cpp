// The program's menu without a window: clang++ -std=c++20 -O2 -I. port/app/test/menu.cpp port/app/{settings,canvas,letters}.cpp -o build/port/test_menu && build/port/test_menu
// (from the project's folder, and once more with -fsanitize=address,undefined)
#include "../letters.h"
#include "../settings.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>

int wrong = 0;
void check(bool right, int line, const char *what)
{
    if (!right)
        printf("line %d: %s\n", line, what), wrong++;
}
#define CHECK(what) check(what, __LINE__, #what)

int W = 1920, H = 1080;
MenuAbout about = {"some.iso", "Ready", true, "None yet", "None"};
bool fresh;
MenuWish press(bool MenuInput::*which) { MenuInput in; in.*which = true; const MenuWish w = menuInput(in, about); menuPicture(W, H, about, fresh); return w; }
MenuWish point(float x, float y, bool click) { MenuInput in; in.x = x, in.y = y, in.click = click; const MenuWish w = menuInput(in, about); menuPicture(W, H, about, fresh); return w; }
// The middle of a text in the last picture; number: of several that are the same, the first is 0
const MenuText *find(const char *text, int number = 0)
{
    for (const MenuText &t : menuTexts())
        if (t.text == text && !number--)
            return &t;
    return nullptr;
}
MenuWish click(const char *text, int number = 0)
{
    const MenuText *t = find(text, number);
    if (!t)
        return printf("there is no \"%s\"\n", text), wrong++, MenuWish::CLOSED;
    return point(t->x + t->width / 2, t->y + t->height / 2, true);
}
// The chosen line, by its light: a text that begins right of it at the same height
bool chosen(const char *text)
{
    float x, y;
    const MenuText *t = find(text);
    return t && menuLight(x, y) && y > t->y && y < t->y + t->height && x < t->x && t->x - x < t->height * 1.5f;
}
uint8_t cover(const std::vector<uint8_t> &p, float x, float y) { return p[(size_t(y) * size_t(W) + size_t(x)) * 4 + 3]; }

void menus()
{
    settingsLoad("build/port/test_settings.txt");
    menuOpen(true), menuPicture(W, H, about, fresh);
    CHECK(fresh), menuPicture(W, H, about, fresh), CHECK(!fresh);
    about.controllers = "Another", menuPicture(W, H, about, fresh), CHECK(fresh), CHECK(find("Another"));
    CHECK(chosen("Play")), CHECK(press(&MenuInput::choose) == MenuWish::PLAY);
    about.good = false, CHECK(press(&MenuInput::choose) == MenuWish::DISC), CHECK(find("Ready")), about.good = true;
    CHECK(press(&MenuInput::up) == MenuWish::NOTHING), CHECK(chosen("Quit")), CHECK(press(&MenuInput::choose) == MenuWish::QUIT);
    about.disc = "", about.good = false, menuPicture(W, H, about, fresh), CHECK(find("choose an image of your disc")), about.disc = "some.iso", about.good = true;
    // with the mouse
    CHECK(click("Play") == MenuWish::PLAY), CHECK(click("Disc Image") == MenuWish::DISC), CHECK(click("Saved Games") == MenuWish::FOLDER), CHECK(click("Quit") == MenuWish::QUIT);
    CHECK(point(W * 0.7f, H * 0.5f, true) == MenuWish::NOTHING), CHECK(point(20, 20, true) == MenuWish::NOTHING), CHECK(chosen("Quit"));
    // a line that is chosen by the mouse stays so while the mouse does not move, wherever in it that is
    for (float y = H * 0.45f; y < H * 0.85f; y++) {
        float x, before, after;
        point(W * 0.12f, y, false), menuLight(x, before), point(W * 0.12f, y, false), menuLight(x, after);
        CHECK(before == after);
    }
    // the renderer's light can be seen: nothing lies over its middle
    float x, y;
    CHECK(menuLight(x, y) && cover(menuPicture(W, H, about, fresh), x, y) < 8);
    CHECK(click("Settings") == MenuWish::NOTHING);              // the settings, page by page
    CHECK(menuLight(x, y) && cover(menuPicture(W, H, about, fresh), x, y) < 8);
    CHECK(chosen("Screen"));
    const int lines = chosenSettings.lines;
    press(&MenuInput::down), CHECK(chosen("Resolution"));
    press(&MenuInput::right), CHECK(chosenSettings.lines != lines), press(&MenuInput::left), CHECK(chosenSettings.lines == lines);
    press(&MenuInput::left), CHECK(chosenSettings.lines == 2160), press(&MenuInput::right), CHECK(chosenSettings.lines == lines);      // round the end
    press(&MenuInput::up), CHECK(chosen("Screen"));
    click("\u203A", 1), CHECK(chosenSettings.lines == 1), CHECK(find("Double the window (2160p)")), click("\u2039", 1), CHECK(chosenSettings.lines == lines), CHECK(chosen("Resolution"));      // its arrows
    about.rate = 120, menuPicture(W, H, about, fresh), CHECK(fresh), CHECK(find("Same as the display (120)")), about.rate = 0;
    menuPicture(W, H, about, fresh), click("Game"), CHECK(chosen("Camera")), press(&MenuInput::right), CHECK(chosenSettings.camera == 115);
    CHECK(chosenSettings.balance == 0), press(&MenuInput::down), CHECK(chosen("Balance")), press(&MenuInput::right), CHECK(chosenSettings.balance == 1), press(&MenuInput::up);        // the second page, by its name
    press(&MenuInput::next), CHECK(chosen("Volume")), press(&MenuInput::next), CHECK(chosen("Screen")), press(&MenuInput::previous), CHECK(chosen("Volume"));
    Settings now = chosenSettings;
    settingsSave(), chosenSettings = Settings(), settingsLoad("build/port/test_settings.txt");
    CHECK(chosenSettings.camera == now.camera && chosenSettings.lines == now.lines && chosenSettings.balance == 1);
    press(&MenuInput::up), press(&MenuInput::up), press(&MenuInput::choose);    // everything as on the PS2
    CHECK(chosenSettings.camera == 100 && chosenSettings.lines == 448 && !chosenSettings.wide && !chosenSettings.balance && chosenSettings.rate == 60 && !chosenSettings.smooth && chosenSettings.start == 1);
    CHECK(press(&MenuInput::back) == MenuWish::NOTHING), CHECK(menuIsOpen()), CHECK(chosen("Settings"));
    menuOpen(false), menuPicture(W, H, about, fresh), CHECK(chosen("Volume")), CHECK(click("Back to the game") == MenuWish::CLOSED), CHECK(!menuIsOpen()), CHECK(!menuLight(x, y));
    menuOpen(false), menuPicture(W, H, about, fresh), CHECK(press(&MenuInput::back) == MenuWish::CLOSED), CHECK(!menuIsOpen());
}

// The pages of the running game: what is changed there is for the program to do
std::vector<MenuPage> character()
{
    std::vector<MenuPage> p = {{"Character", {{"Level", "3", "How far"}, {"Gold", "500", ""}}}, {"Skills", {}}, {"Equipment", {{"Weapon", "A very long name of an axe of fire and ice", "Damage 12 to 18, fire damage 24-36."}}}, {"Magic", {{"Power 1", "Lightning burst", "Words"}}}, {"Potions", {{"Healing", "Lesser Healing Potion", "Words"}}}};
    for (int k = 0; k < 17; k++)
        p[1].rows.push_back({"Skill number " + std::to_string(k), std::to_string(k), "What it does, in some more words. The game asks for level 20."});
    return p;
}
void changes()
{
    W = 1920, H = 1080, about = {"some.iso", "Ready", true, "None yet", "None"}, about.more = character();
    menuOpen(true), menuPicture(W, H, about, fresh), press(&MenuInput::down), press(&MenuInput::down), press(&MenuInput::choose), CHECK(!find("Skills")), press(&MenuInput::back);      // before the game there is nobody
    CHECK(click("Edit Character") == MenuWish::NOTHING && find("Play"));         // no saved game, no character
    about.saved = {{"Tester", "High Elf Wizard, level 3", ""}, {"Another and 2 more", "Wood Elf Ranger, level 50", ""}};
    menuOpen(true), menuPicture(W, H, about, fresh), click("Edit Character"), CHECK(chosen("Tester") && !find("Picture"));
    press(&MenuInput::right), press(&MenuInput::next), press(&MenuInput::down), CHECK(chosen("Another and 2 more"));
    CHECK(press(&MenuInput::choose) == MenuWish::EDIT && menuChange().row == 1), press(&MenuInput::back), CHECK(chosen("Edit Character"));
    click("Settings"), CHECK(find("Picture") && find("Everything as on the PS2")), press(&MenuInput::back);
    menuOpen(false), menuPicture(W, H, about, fresh), CHECK(find("Triangle or I") && !find("Skills"));        // the editor is not in the settings, only the way to it
    menuOpenEditor(), menuPicture(W, H, about, fresh), CHECK(chosen("Level") && find("CHARACTER") && !find("Picture") && !find("Save the game"));
    about.canSave = true, menuPicture(W, H, about, fresh), CHECK(click("Save the game") == MenuWish::SAVE), about.canSave = false, click("Level");
    CHECK(press(&MenuInput::right) == MenuWish::CHANGE && menuChange().page == 0 && menuChange().row == 0 && menuChange().by == 1);
    press(&MenuInput::down), CHECK(press(&MenuInput::left) == MenuWish::CHANGE && menuChange().row == 1 && menuChange().by == -1);
    press(&MenuInput::next), press(&MenuInput::next), CHECK(chosen("Weapon")), CHECK(press(&MenuInput::choose) == MenuWish::CHANGE && menuChange().page == 2 && menuChange().by == 0);
    CHECK(click("\u203A") == MenuWish::CHANGE && menuChange().by == 1), CHECK(!find("Everything as on the PS2"));
    about.more[2].rows[0].value = "Another", menuPicture(W, H, about, fresh), CHECK(fresh && find("Another"));
    about.more.clear(), menuPicture(W, H, about, fresh), CHECK(!menuIsOpen() && !fresh);         // he died meanwhile
    about.more = character(), menuOpenEditor(), menuPicture(W, H, about, fresh), about.more.clear(), CHECK(press(&MenuInput::right) == MenuWish::CLOSED && !menuIsOpen());
    about.more = character(), menuOpenEditor(), menuPicture(W, H, about, fresh), CHECK(click("Back to the game") == MenuWish::CLOSED);
}

// The warp menu: a page for each act
std::vector<MenuPage> acts()
{
    std::vector<MenuPage> p(5);
    for (size_t k = 0; k < p.size(); k++)
        p[k].name = "Act " + std::to_string(k + 1), p[k].rows.assign(15, {"A Place of the Dungeon", "", "This is another act. The game then forgets your quest log, and what you did in the places of the act you leave. To keep a way back, save first, and use another save afterwards."});
    p[0].rows[0].name = "Kelethin", p[0].rows[1] = {"Goblin Caves", "Part 1 of 4", ""};
    return p;
}
void warps()
{
    W = 1920, H = 1080, about = {"some.iso", "Ready", true, "None yet", "None"};
    menuOpen(true), menuPicture(W, H, about, fresh), CHECK(!find("Warp") && find("Play"));          // it belongs to the running game
    about.saved = {{"Tester", "High Elf Wizard, level 3", ""}};
    menuOpen(true), menuPicture(W, H, about, fresh);
    click("Edit Character"), CHECK(press(&MenuInput::choose) == MenuWish::EDIT), press(&MenuInput::back);
    CHECK(click("Saved Games") == MenuWish::FOLDER && click("Quit") == MenuWish::QUIT);
    about.more = acts(), about.canSave = true, menuOpenEditor(GameMenu::WARP), menuPicture(W, H, about, fresh);
    CHECK(chosen("Kelethin") && menuWhich() == GameMenu::WARP && find("Triangle or I") && !find("Save the game") && find("\u203A"));
    CHECK(press(&MenuInput::choose) == MenuWish::CHANGE && menuChange().page == 0 && menuChange().row == 0 && menuChange().by == 0);
    press(&MenuInput::down), CHECK(press(&MenuInput::right) == MenuWish::CHANGE && menuChange().row == 1 && menuChange().by == 1);
    press(&MenuInput::next), CHECK(!find("Kelethin") && !find("\u203A"));
    menuOpenEditor(), CHECK(menuIsEditor() && menuWhich() == GameMenu::CHARACTER);
    about.more = acts(), about.more[3].rows.assign(3, {"An event", MenuRow::CHECKED, ""}), menuOpenEditor(GameMenu::STORY, 3), menuPicture(W, H, about, fresh), CHECK(find("STORY") && find(MenuRow::CHECKED) && !find("\u203A") && !find("Save the game")), CHECK(press(&MenuInput::choose) == MenuWish::CHANGE && menuChange().page == 3);
    menuClose();
}

// No text leaves the picture or lies over another
void layout(const char *what)
{
    const std::vector<MenuText> &all = menuTexts();
    for (size_t i = 0; i < all.size(); i++) {
        const MenuText &a = all[i];
        if (a.x < 0 || a.y < 0 || a.x + a.width > float(W) || a.y + a.height > float(H))
            printf("%d x %d, %s: \"%s\" leaves the picture\n", W, H, what, a.text.c_str()), wrong++;
        for (size_t k = 0; k < i; k++)
            if (const MenuText &b = all[k]; a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height * 0.9f && b.y < a.y + a.height * 0.9f)
                printf("%d x %d, %s: \"%s\" lies over \"%s\"\n", W, H, what, a.text.c_str(), b.text.c_str()), wrong++;
        // what stands beside a vine; letters above it may reach down to it
        for (const MenuText &v : menuVines())
            if (const float middle = v.y + v.height / 2; middle > a.y && middle < a.y + a.height * 0.9f && a.x + a.width > v.x && a.x < v.x + v.width)
                printf("%d x %d, %s: the vine runs through \"%s\"\n", W, H, what, a.text.c_str()), wrong++;
    }
    for (const MenuText &v : menuVines())
        CHECK(v.x >= 0 && v.x + v.width < float(W));
}
void sizes()
{
    const MenuAbout usual = {"Champions of Norrath (USA).iso", "Ready", true, "", "8BitDo Ultimate 2", 120, "today, 09:38"},
                    none = {"", "", false, "None yet", "None. Keyboard: WASD to walk, Space, K, I and L for the buttons", 60},
                    bad = {std::string(300, 'x') + "\xC3\xA9.iso", "This is another version of the game. Only the American one (SLUS-20565) can be played.", false, "12 saved games, the last from 31.12.2026, 23:59",
                           "DualSense Wireless Controller, Xbox Wireless Controller, 8BitDo Ultimate 2, Pro Controller", 240};
    for (auto [w, h] : {std::pair{640, 448}, {640, 480}, {800, 600}, {1024, 768}, {1280, 720}, {1280, 800}, {2560, 1080}, {3440, 1440}, {1920, 1080}, {3024, 1964}, {3840, 2160}, {5120, 1440}, {448, 640}, {480, 900}, {700, 460}, {1080, 1920}, {400, 440}}) {
        W = w, H = h;
        for (const MenuAbout &a : {usual, none, bad}) {
            about = a;
            menuOpen(true, a.good ? 0 : 1), menuPicture(W, H, about, fresh);
            for (int k = 0; k < 7; k++)
                layout("first page"), press(&MenuInput::down);
        }
        about = bad, about.more = character(), about.canSave = true;
        about.saved.assign(12, {"Tester and 3 more", "Dark Elf Shadow Knight, level 50 (31.12.2026, 23:59)", "The game starts where this one was saved."});
        menuOpen(true, 3), menuPicture(W, H, about, fresh), press(&MenuInput::choose);
        for (int k = 0; k < 13; k++)
            layout("saved games"), press(&MenuInput::down);
        menuOpenEditor(), menuPicture(W, H, about, fresh);
        for (int p = 0; p < 5; p++, press(&MenuInput::next))
            for (int k = 0; k < (p == 1 ? 19 : 5); k++)
                layout("editor"), press(&MenuInput::down);
        about.more = acts(), menuOpenEditor(GameMenu::WARP), menuPicture(W, H, about, fresh);
        for (int k = 0; k < 16; k++)
            layout("warp"), press(&MenuInput::down);
        for (MenuPage &p : about.more)
            for (MenuRow &r : p.rows)
                r.value = MenuRow::PARTLY;
        menuOpenEditor(GameMenu::STORY), menuPicture(W, H, about, fresh);
        for (int k = 0; k < 16; k++)
            layout("story"), press(&MenuInput::down);
        for (const bool before : {false, true}) {
            before ? menuOpen(true, 2) : menuOpen(false);
            menuPicture(W, H, about, fresh);
            if (before)
                press(&MenuInput::choose);
            for (int p = 0; p < 3; p++, press(&MenuInput::next))
                for (int k = 0; k < 9; k++)
                    layout(before ? "settings" : "settings over the game"), press(&MenuInput::down);
        }
    }
    for (auto [w, h] : {std::pair{1, 1}, {2, 2000}, {2000, 2}, {60, 900}, {900, 60}, {200, 150}}) {           // these only have to end well
        W = w, H = h;
        menuOpen(true), menuPicture(W, H, about, fresh), menuOpen(false), menuPicture(W, H, about, fresh), press(&MenuInput::down), point(5, 5, true);
    }
}

void time()
{
    W = 3024, H = 1964, about = {"Champions of Norrath (USA).iso", "Ready", true, "", "8BitDo Ultimate 2", 120, "today, 09:38"};
    auto since = [now = std::chrono::steady_clock::now()]() mutable { const auto was = now; now = std::chrono::steady_clock::now(); return std::chrono::duration<double, std::milli>(now - was).count(); };
    menuOpen(true), menuPicture(W, H, about, fresh);
    const double first = since();
    double worst = 0, worstSettings = 0;
    for (int k = 0; k < 10; k++)
        press(&MenuInput::down), worst = std::max(worst, since());
    menuOpen(false), menuPicture(W, H, about, fresh);
    const double settings = since();
    for (int k = 0; k < 18; k++)
        press(&MenuInput::down), worstSettings = std::max(worstSettings, since());
    printf("drawn at %d x %d: the first page %.0f ms, another line at most %.0f ms; the settings %.0f ms, another line at most %.0f ms\n", W, H, first, worst, settings, worstSettings);
}

// ---------------------------------------------------------------- the typefaces
std::string bytes(const char *name)
{
    std::ifstream in(std::string("port/app/fonts/") + name, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}
void use(Font &f)
{
    Mask m;
    m.begin(0, 0, 300, 60);
    f.write(m, 3, 40, "AVATAR To fi ffl \xC3\xA9 90 %", {30, 0, 0.01f});
    for (int g = -1; g < 70000; g += 97)
        f.outline(g), f.advance(g), f.kern(g & 0xFFFF, (g * 7) & 0xFFFF);
    for (uint32_t c = 0; c < 0x30000; c += 251)
        f.glyph(c);
}
void letters()
{
    Font &title = face(Face::TITLE), &text = face(Face::TEXT), &italic = face(Face::ITALIC);
    for (Font *f : {&title, &text, &italic}) {
        CHECK(f->good() && f->glyph('A') && f->glyph(0xE9) && f->glyph(0x2026) && f->glyph(0x2039) && f->glyph(0x201C) && !f->glyph(0x4E00) && !f->glyph(0x1F600));
        CHECK(f->glyphs("e\xCC\x81u\xCC\x88") == f->glyphs("\xC3\xA9\xC3\xBC"));            // as the Mac's file system writes them
        CHECK(f->glyphs("\xE4\xB8\xAD") == f->glyphs("?")), CHECK(!f->glyphs("\xFF\xC3").empty());
        CHECK(f->kern(f->glyph('T'), f->glyph('o')) < 0 && f->kern(f->glyph('A'), f->glyph('V')) < 0);
    }
    CHECK(text.glyphs("fi").size() == 1 && text.glyphs("fl").size() == 1 && italic.glyphs("fi").size() == 1 && text.glyphs("fi", false).size() == 2);
    CHECK(readUtf8(writeUtf8({0x41, 0xE9, 0x2026, 0x1F600})) == (std::vector<uint32_t>{0x41, 0xE9, 0x2026, 0x1F600}));
    // what a letter covers is the area inside its outline, at any size
    for (const float size : {12.0f, 40.0f, 300.0f}) {
        Mask m = text.room(0, 0, "O", {size}, 2);
        fillOutline(m, text.outline(text.glyph('O')), size / text.unitsPerEm(), 0.3f, 0.2f);
        double area = 0, sum = 0;
        for (const auto &l : text.outline(text.glyph('O')))
            for (size_t i = 0; i < l.size(); i++)
                area += (double(l[i].x) * l[(i + 1) % l.size()].y - double(l[(i + 1) % l.size()].x) * l[i].y) / 2;
        for (const float c : m.cover)
            sum += c;
        CHECK(std::fabs(sum / (std::fabs(area) * size * size / 1e6) - 1) < 0.002);
    }
    // a box from 1.25 to 3.5 covers parts of pixels exactly
    Mask box;
    box.begin(0, 0, 5, 2);
    fillOutline(box, {{{1.25f, -2}, {1.25f, 0}, {3.5f, 0}, {3.5f, -2}}}, 1, 0, 0);
    CHECK(std::fabs(box.at(1, 0) - 0.75f) < 1e-5f && std::fabs(box.at(2, 1) - 1) < 1e-5f && std::fabs(box.at(3, 1) - 0.5f) < 1e-5f && box.at(0, 0) == 0 && std::fabs(box.at(4, 0)) < 1e-5f);

    // the other kind of table for the letters' numbers (12), which none of the three has: put at the end of a font
    std::string d = bytes("SortsMillGoudy-Regular.ttf");
    CHECK(d.size() > 1000);
    auto get = [&](size_t at, int n) { uint32_t v = 0; while (n--) v = v << 8 | uint8_t(d[at++]); return v; };
    auto put = [&](size_t at, uint32_t v) { for (int i = 3; i >= 0; i--, v >>= 8) d[at + size_t(i)] = char(v); };
    for (size_t e = 12; e < 12 + 16 * get(4, 2); e += 16)
        if (!d.compare(e, 4, "cmap")) {
            put(e + 8, uint32_t(d.size())), put(e + 12, 12 + 16 + 24);
            const uint32_t numbers[] = {1, 0x0003000A, 12, 0x000C0000, 16 + 24, 0, 2, 'A', 'C', 50, 0x1F600, 0x1F601, 90};
            for (const uint32_t n : numbers)
                d += std::string(4, 0), put(d.size() - 4, n);
            break;
        }
    Font twelve((const uint8_t *)d.data(), d.size());
    CHECK(twelve.glyph('A') == 50 && twelve.glyph('C') == 52 && twelve.glyph('D') == 0 && twelve.glyph(0x1F601) == 91 && twelve.glyph('@') == 0);

    // the older table for kerning, which none of them has either: in the place of the newer one
    d = bytes("SortsMillGoudy-Regular.ttf");
    for (size_t e = 12; e < 12 + 16 * get(4, 2); e += 16)
        if (!d.compare(e, 4, "GPOS")) {
            d.replace(e, 4, "kern"), put(e + 8, uint32_t(d.size())), put(e + 12, 36);
            const uint32_t pairs[] = {1, 0x00000020, 0x00010003, 0x000C0001, 0x00060005, 0x0007FFCE, 0x00060001, 0xFFFF0009, 0x00020014};
            for (const uint32_t n : pairs)
                d += std::string(4, 0), put(d.size() - 4, n);
            break;
        }
    Font old((const uint8_t *)d.data(), d.size());
    CHECK(old.kern(5, 7) == -50 && old.kern(6, 1) == -1 && old.kern(9, 2) == 20 && old.kern(5, 8) == 0);

    // damaged files: nothing outside may be read (with -fsanitize=address, each copy has its own memory)
    unsigned random = 1;
    auto next = [&] { random = random * 1664525 + 1013904223; return random >> 8; };
    for (const char *name : {"LibreCaslonDisplay-Regular.ttf", "SortsMillGoudy-Regular.ttf", "SortsMillGoudy-Italic.ttf"}) {
        const std::string whole = bytes(name);
        for (int turn = 0; turn < 60; turn++) {
            const size_t n = turn % 3 ? whole.size() : next() % whole.size();
            std::unique_ptr<uint8_t[]> copy(new uint8_t[n + !n]);
            std::memcpy(copy.get(), whole.data(), n);
            for (int k = 0; n && k < (turn % 3 == 1 ? 40 : 4000); k++)
                copy[turn % 2 ? next() % n : next() % std::min<size_t>(n, 30000)] = uint8_t(next());
            Font f(copy.get(), n);
            use(f);
        }
    }
}

int main()
{
    letters(), menus(), changes(), warps(), sizes(), time();
    remove("build/port/test_settings.txt");
    printf(wrong ? "%d WRONG\n" : "all right\n", wrong);
    return wrong != 0;
}
