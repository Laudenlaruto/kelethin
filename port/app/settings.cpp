#include "settings.h"

#include "canvas.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <utility>

#ifdef __ANDROID__
Settings chosenSettings = {.lines = 720, .rate = 60, .edges = 0};       // less for a phone to draw
#else
Settings chosenSettings;
#endif

#ifdef __APPLE__
#define WHOLE_KEY "Command F"
#define SETTINGS_KEY "Command and comma"
#else
#define WHOLE_KEY "F11"
#define SETTINGS_KEY "F1"
#endif

namespace {
struct Choice { int value; const char *name; };
struct Item {
    const char *key, *name;
    int *value;
    int original;                               // what comes closest to the PS2
    const char *about;
    std::vector<Choice> choices;
};
struct Page { const char *name; std::vector<Item> items; };
Settings &s = chosenSettings;
const std::vector<Page> pages = {
    {"Picture", {
#ifndef __ANDROID__
        {"screen", "Screen", &s.screen, 1, "A window, or the whole screen. " WHOLE_KEY " changes it at any time.", {{0, "Window"}, {1, "Whole screen"}}},
#endif
        {"lines", "Resolution", &s.lines, 448, "Its own resolution is right for most; a higher one is still finer, but much more work for the graphics card.",
         {{0, "Same as the window"}, {1, "Double the window"}, {448, "448p (PS2)"}, {720, "720p"}, {1080, "1080p (Full HD)"}, {1440, "1440p"}, {2160, "2160p (4K)"}}},
        {"wide", "Picture shape", &s.wide, 0, "Filling a wide one shows more at both sides; in a few scenes the scenery ends there.", {{0, "4:3 (PS2)"}, {1, "Fill the window"}}},
        {"rate", "Frame rate", &s.rate, 60, "Above 60 movements become smoother; the speed of the game stays the same.", {{60, "60 (PS2)"}, {0, "Same as the display"}}},
        {"smooth", "Interface", &s.smooth, 0, "Whether letters and symbols are smooth, or show their pixels.", {{0, "Pixels (PS2)"}, {1, "Smooth"}}},
        {"shadows", "Shadows", &s.shadows, 0, "Fine shadows have clear outlines; the PS2\u2019s were coarse.", {{0, "Coarse (PS2)"}, {1, "Fine"}}},
        {"edges", "Edges", &s.edges, 0, "Whether the outlines of everything are smooth, or show their steps.", {{0, "Jagged (PS2)"}, {1, "Smooth"}}},
        {"blur", "Trails", &s.blur, 1, "Some blows and changes of scene leave a trail. Switch it off if that is unpleasant.", {{0, "Off"}, {1, "On (PS2)"}}},
    }},
    {"Game", {
        {"camera", "Camera", &s.camera, 100, "How far the camera stands from you.", {{80, "Nearer"}, {100, "As on the PS2"}, {115, "A little further away"}, {130, "Further away"}, {150, "Far away"}}},
        {"balance", "Balance", &s.balance, 0, "Improved: Stamina and Intelligence count for more, Intelligence strengthens spells, and a summoned skeleton grows with you.", {{0, "Original (PS2)"}, {1, "Improved"}}},
        {"textures", "Textures", &s.textures, 0, "Sharp ones come from the folder \u201Ctextures\u201D beside your saved games; where one is missing, the original is shown.", {{0, "Original (PS2)"}, {1, "Sharp"}}},
        {"meter", "Performance", &s.meter, 0, "Frame rate, late images and what the time goes into, in the corner. F3 changes it at any time.", {{0, "Hidden"}, {1, "Shown"}}},
        {"start", "This start screen", &s.start, 1, "Without it the program goes straight into the game. " SETTINGS_KEY " opens the settings there, too.", {{1, "Show it"}, {0, "Straight into the game"}}},
    }},
    {"Sound and controller", {
        {"volume", "Volume", &s.volume, 100, "Of everything; music and voices have their own in the game\u2019s options.",
         {{0, "Off"}, {10, "10 %"}, {20, "20 %"}, {30, "30 %"}, {40, "40 %"}, {50, "50 %"}, {60, "60 %"}, {70, "70 %"}, {80, "80 %"}, {90, "90 %"}, {100, "100 %"}}},
        {"keys", "Keyboard", &s.keys, 0, "On its own, two can play with one controller: it takes the first free place.", {{0, "Shared with player 1"}, {1, "A player of its own"}}},
        {"rumble", "Rumble", &s.rumble, 1, "Whether the controller shakes with the blows.", {{0, "Off"}, {1, "On"}}},
    }},
};
std::string file;
bool changed = true;

// ---------------------------------------------------------------- where the menu is
bool open = false, before = false, settings = false, redraw = true;     // before: before the game; settings: that page, else the first one
int line = 0, first = 0, page = 0;
int drawnWidth = 0, drawnHeight = 0;
Canvas canvas;
struct Spot { float x, y, w, h; int line, side; };     // side: -1 and 1 the arrows of a setting, 2 a page's name (line: which), 3 what a button does (line: Does)
std::vector<Spot> spots;

std::vector<MenuPage> more;                     // MenuAbout::more
bool picking = false, editing = false;          // in place of the settings: which saved game to edit, and the editor
GameMenu which = GameMenu::CHARACTER;           // what both are for
MenuPage picks = {"Which saved game?", {}};
bool canSave = false;
MenuChange asked;
int pageCount() { return picking ? 1 : int(editing ? more.size() : pages.size()); }
bool ownPage() { return !picking && !editing; }
const MenuPage &morePage() { return picking ? picks : more[size_t(page)]; }

const char *const entries[] = {"Play", "Disc Image", "Settings", "Edit Character", "Saved Games", "Quit"};
const int ENTRIES = 6, EDIT = 3;

bool saveLine() { return canSave && editing && which == GameMenu::CHARACTER; }
int rows() { return ownPage() ? int(pages[size_t(page)].items.size()) : int(morePage().rows.size()); }
int count() { return settings ? rows() + (ownPage() || saveLine() ? 2 : 1) : ENTRIES; }      // below the settings: everything as on the PS2; back
void know(const MenuAbout &about)
{
    more = about.more, picks.rows = about.saved, canSave = about.canSave;
    if (editing && more.empty())                // the character cannot be changed any more
        open = editing = false, page = line = 0;
    line = std::min(line, count() - 1);
}
int place(const Item &i)
{
    for (size_t k = 0; k < i.choices.size(); k++)
        if (i.choices[k].value == *i.value)
            return int(k);
    return 0;
}
void change(int by)
{
    const Item &i = pages[size_t(page)].items[size_t(line)];
    const int n = int(i.choices.size());
    *i.value = i.choices[size_t((place(i) + by + n) % n)].value;
    settingsSave();
}
void original()
{
    for (const Page &p : pages)
        for (const Item &i : p.items)
            if (i.value != &s.screen && i.value != &s.start)
                *i.value = i.original;
    settingsSave();
}
void toPage(int p) { page = (p + pageCount()) % pageCount(), line = 0, redraw = true; }

// What a choice comes to now, where it depends on the window or the display
std::string named(const Item &i, const Choice &c, const MenuAbout &about)
{
    std::string t = c.name;
    if (i.value == &s.lines && c.value < 2)
        t += " (" + std::to_string(drawnHeight * (c.value + 1)) + "p)";
    if (i.value == &s.rate && !c.value && about.rate)
        t += " (" + std::to_string(about.rate) + ")";
    return t;
}
std::string explained(const Item &i, const MenuAbout &about)
{
    std::string t = i.about;
    if (i.value == &s.lines || i.value == &s.wide)
        t = "Your window is now " + std::to_string(drawnWidth) + " x " + std::to_string(drawnHeight) + " pixels. " + t;
    if (i.value == &s.rate && about.rate)
        t = "Your display shows " + std::to_string(about.rate) + " a second. " + t;
    return t;
}

// ---------------------------------------------------------------- what it looks like
// Everything is measured in parts of a picture of 1920 x 1080; `unit` is how many pixels one of them is. What is small there does not get smaller than can be read.
float unit = 1, smallest = 1;                   // smallest: below 1 in windows too small for letters that can be read
const float LEFT = 148;
float px(float size, float least = 0) { return std::max(size * unit, least * smallest); }

bool lit = false;                               // the chosen line's light
float lightX = 0, lightY = 0;
std::vector<MenuText> texts, vines;

enum class Ink { PALE, QUIET, FAINT, GOLD, RED, CHOSEN, PAGE };
struct Style {
    Face face = Face::TEXT;
    float size = 20;
    Ink ink = Ink::PALE;
    float apart = 0, weight = 0.008f;
    Font::Style letters() const { return {size, apart, weight}; }
};
float length(const std::string &t, const Style &s) { return face(s.face).length(t, s.letters()); }

// What was drawn once is kept as long as it is needed: when another line is chosen, only two are new
struct Piece { Canvas canvas; long used = 0; };
std::unordered_map<std::string, Piece> kept;
long drawings = 0;
template <class F> void piece(const std::string &name, int x, int y, F make)
{
    const auto [there, added] = kept.try_emplace(name);
    Piece &p = there->second;
    p.used = drawings;
    if (added)
        make(p.canvas);
    canvas.place(p.canvas, x, y);
}
void forgetOld()
{
    size_t all = 0;
    for (const auto &[name, p] : kept)
        all += p.canvas.pixels.size();
    for (long age = 30; all > (24u << 20) && age >= 0; age -= 10)
        for (auto i = kept.begin(); i != kept.end();)
            if (i->second.used < drawings - age)
                all -= i->second.canvas.pixels.size(), i = kept.erase(i);
            else
                ++i;
}

const Light LAMP = {1, 0.52f, 0.17f};
// A line of text with a dark seam, so that it can be read on whatever is behind; returns how long it is
float write(float x, float y, const std::string &t, const Style &s)
{
    Font &f = face(s.face);
    const int at = int(std::lround(x)), base = int(std::lround(y));
    const float wide = f.length(t, s.letters());
    std::ostringstream name;
    name << int(s.face) << ' ' << int(s.ink) << ' ' << s.size << ' ' << s.apart << ' ' << s.weight << ' ' << before << settings << ' ' << t;
    piece(name.str(), at, base, [&](Canvas &c) {
        const bool chosen = s.ink == Ink::CHOSEN;
        const float near = std::max(1.0f, s.size * 0.07f), far = std::max(2.0f, s.size * (s.size < 30 * unit ? 0.36f : 0.25f)), glow = s.size * 0.5f;
        Mask m = f.room(0, 0, t, s.letters(), int(3 * (chosen ? std::max(glow, far) : far)) + 2);
        f.write(m, 0, 0, t, s.letters());
        c.begin(m);
        c.shade(mixed(soft(m, far), before ? 1.15f : 1.7f, soft(m, near), before ? 0.3f : 0.4f), 1);
        if (chosen)
            c.glow(mixed(soft(m, glow), settings ? 0.5f : 0.85f, soft(m, s.size * 0.155f), settings ? 0.25f : 0.4f), LAMP, 1);
        const Color pale = shown(light(0xF4EFE0) * 0.80f), quiet = shown(light(0xC9D2CC) * 0.62f), faint = shown(light(0xB9C4BE) * 0.38f), gold = shown(light(0xE2AE62) * 1.05f), red = shown(Light{1.2f, 0.25f, 0.14f});
        const Color page = shown(between(light(0xFFC46A), light(0xFFF4D8), 0.45f) * 1.1f);
        std::vector<Color> rows;                // the chosen line is brighter above, where the light falls on it
        for (int k = 0; chosen && k < m.height; k++)
            rows.push_back(shown(between(light(0xFFC46A), light(0xFFF4D8), std::clamp(float(-m.top - k) / (s.size * 0.69f), 0.0f, 1.0f)) * 1.35f));
        c.lay(m, [&](int, int row) { return chosen ? rows[size_t(row - m.top)] : s.ink == Ink::PALE ? pale : s.ink == Ink::QUIET ? quiet : s.ink == Ink::FAINT ? faint : s.ink == Ink::GOLD ? gold : s.ink == Ink::RED ? red : page; });
    });
    texts.push_back({t, float(at), float(base) - s.size * 0.72f, wide, s.size * 0.95f});
    return wide;
}

// Something too long loses its end, or its middle: a file's name says most at both ends
std::string fitting(const std::string &t, const Style &s, float wide, bool middle = true)
{
    if (length(t, s) <= wide)
        return t;
    const std::vector<uint32_t> all = readUtf8(t);
    size_t low = 0, high = all.size();
    std::string best;
    while (low < high) {                        // how many letters can stay
        const size_t m = (low + high) / 2;
        const size_t behind = middle ? m / 3 : 0;
        std::vector<uint32_t> some(all.begin(), all.begin() + long(m - behind));
        some.push_back(0x2026), some.insert(some.end(), all.end() - long(behind), all.end());
        if (const std::string u = writeUtf8(some); length(u, s) <= wide)
            best = u, low = m + 1;
        else
            high = m;
    }
    return best;
}
// Words in lines that are no longer than `wide`; in as few as possible, but all about as long
std::vector<std::string> wrapped(const std::string &t, const Style &s, float wide)
{
    struct Word { std::string text; float across; };
    std::vector<Word> words;
    std::istringstream in(t);
    for (std::string w; in >> w;)
        w = fitting(w, s, wide), words.push_back({w, length(w, s)});
    const float space = length("n n", s) - length("nn", s);
    auto lines = [&](float most) {
        std::vector<std::string> all;
        float at = 0;
        for (const Word &w : words)
            if (!all.empty() && at + space + w.across <= most)
                all.back() += " " + w.text, at += space + w.across;
            else
                all.push_back(w.text), at = w.across;
        return all;
    };
    std::vector<std::string> best = lines(wide);
    for (float w = wide * 0.97f; best.size() > 1 && w > wide * 0.5f; w *= 0.97f)
        if (std::vector<std::string> other = lines(w); other.size() == best.size())
            best = std::move(other);
        else
            break;
    return best;
}

// The fine vine under the chosen line, which fades away to the right, `beyond` behind the last letter
void underline(float x, float y, float wide, float size, float beyond = 1e9f)
{
    const float k = size / 58, tail = std::clamp(beyond, 0.0f, 110 * k);
    vines.push_back({"", x, y - 3 * k, wide + tail, 6 * k});
    piece("vine " + std::to_string(wide) + " " + std::to_string(size) + " " + std::to_string(tail), int(std::lround(x)), int(std::lround(y)), [&](Canvas &c) {
        Mask m;
        const float all = wide + tail;
        m.begin(-int(8 * k) - 3, -int(20 * k) - 3, int(all) + 4, int(24 * k) + 4);
        stroke(m, curve({{0, 2 * k}, {wide * 0.35f, -4 * k}, {wide * 0.7f, 8 * k}, {all, -2 * k}}), 0.3f * k, 2.3f * k, 0.2f * k);
        leaf(m, wide * 0.62f, 2 * k, 17 * k, -0.55f), leaf(m, wide * 0.80f, 2 * k, 15 * k, 0.42f), leaf(m, wide + tail * 0.56f, 0, 14 * k, -0.45f);
        c.begin(m), c.shade(soft(m, 3 * k), 0.6f);
        const Color color = shown(LAMP * 1.1f + light(0x4A3A1E));
        c.lay(m, [&](int, int) { return color; });
    });
}
void lightAt(float x, float y, float size)
{
    lit = true, lightX = x, lightY = y;
    const float k = size / 58;
    if (before) {                               // the renderer's comes from behind, so nothing may cover it
        for (int py = std::max(0, int(y - 40 * k)); py < std::min(canvas.height, int(y + 40 * k) + 1); py++)
            for (int p = std::max(0, int(x - 40 * k)); p < std::min(canvas.width, int(x + 40 * k) + 1); p++) {
                const float d = std::hypot(float(p) + 0.5f - x, float(py) + 0.5f - y) / k;
                uint8_t &a = canvas.pixels[(size_t(py) * size_t(canvas.width) + size_t(p)) * 4 + 3];
                a = uint8_t(float(a) * (1 - std::exp(-d * d / 180)) + 0.5f);
            }
        return;
    }
    piece("light " + std::to_string(size), int(std::lround(x)), int(std::lround(y)), [&](Canvas &c) {
        Mask wide;
        const int r = int(70 * k) + 2;
        wide.begin(-r, -r, r + 1, r + 1);
        Mask small = wide;
        for (int py = -r; py <= r; py++)
            for (int p = -r; p <= r; p++) {
                const float d = std::hypot(float(p), float(py)) / k, end = std::clamp(1.3f - d / 54, 0.0f, 1.0f);
                wide.at(p, py) = end * std::min(1.0f, 0.16f * std::exp(-d / 17) + 0.9f * std::exp(-d * d / 30)), small.at(p, py) = std::exp(-d * d / 9);
            }
        c.begin(wide), c.glow(wide, LAMP, 3.4f);
        c.lay(small, [](int, int) { return shown({2.4f, 2.1f, 1.5f}); });
    });
}

// Letters as if of metal: brighter above, a little uneven, with an edge where the light meets it. `bases`: the lines it stands on
void metal(const Mask &m, const std::vector<float> &bases, float high)
{
    const Light bright = light(0xF3D9A0), deep = light(0xB07A35), edge = light(0xFFF6DC) * 1.5f;
    const int off = std::max(1, int(std::lround(unit)));
    for (int y = std::max(m.top, 0); y < std::min(m.top + m.height, canvas.height); y++) {
        float base = bases.back();
        for (size_t k = bases.size(); k-- > 0;)
            if (float(y) < bases[k] + high * 0.1f)
                base = bases[k];
        const float h = std::clamp((base - float(y)) / high, 0.0f, 1.0f), t = std::clamp((h - 0.40f) / 0.12f, 0.0f, 1.0f), band = t * t * (3 - 2 * t) * 0.38f;
        for (int x = std::max(m.left, 0); x < std::min(m.left + m.width, canvas.width); x++) {
            const float c = m.at(x, y);
            if (c <= 0.004f)
                continue;
            const Light own = between(deep, bright, std::clamp(h * 0.55f + band + cloudy(float(x) / unit * 0.018f, float(y) / unit * 0.10f, 7) * 0.42f - 0.05f, 0.0f, 1.0f)) * 1.16f;
            const float above = m.has(x - off, y - off) ? m.at(x - off, y - off) : 0;
            canvas.put(x, y, shown(between(own, edge, std::max(0.0f, c - above) * c * 0.75f)), Canvas::stronger(c));
        }
    }
}
// Capitals, the first one larger, which stands `big` high; returns where they end
float capitals(Mask &m, float x, float y, const std::string &t, float big, float small)
{
    Font &f = face(Face::TITLE);
    static const float cap = [&] { float h = 0; for (const auto &l : f.outline(f.glyph('H'))) for (const Font::Point p : l) h = std::max(h, p.y); return std::max(h, 1.0f) / f.unitsPerEm(); }();
    const Font::Style first = {big / cap, 0, 0.018f}, others = {small / cap, 0.130f, 0.029f};
    x += f.write(m, x, y, t.substr(0, 1), first) + 0.035f * others.size;
    return x + f.write(m, x, y, t.substr(1), others);
}
// A vine that grows out of the last letter
void vine(Mask &m, float x, float y, float s)
{
    auto at = [&](float a, float b) { return Font::Point{x + a * s, y + b * s}; };
    auto grow = [&](float a, float b, float size, float angle) { leaf(m, x + a * s, y + b * s, size * s, angle); };
    stroke(m, curve({at(0, 0), at(60, -4), at(118, 26), at(176, 6), at(226, -12), at(250, -52), at(214, -66)}), 0.6f * s, 3.2f * s, 1.6f * s);
    stroke(m, spiral(x + 214 * s, y - 45 * s, 21 * s, -1.57f, -1.45f), 1.6f * s, 1.6f * s, 0.4f * s);
    stroke(m, curve({at(92, 15), at(120, 44), at(160, 46), at(172, 26)}), 0.5f * s, 2.1f * s, 0.5f * s), stroke(m, curve({at(172, 7), at(212, 16), at(256, 8), at(300, -18)}), 1.2f * s, 1.8f * s, 0.3f * s);
    grow(48, 3, 28, -0.95f), grow(84, 13, 24, 0.9f), grow(128, 15, 30, -1.05f), grow(160, 11, 22, 0.55f), grow(204, -6, 24, 0.35f), grow(236, -28, 24, -0.25f);
    grow(252, 8, 22, -0.95f), grow(276, -3, 20, 0.35f), grow(300, -18, 24, -0.62f), grow(172, 27, 15, -0.8f);
}

// What stays the same while the player chooses: the name above, and the darkness at the side of the text
struct Ground { std::string name; std::vector<uint8_t> pixels; std::vector<MenuText> texts; } ground;
void drawGround(float top)
{
    std::ostringstream name;
    name << canvas.width << ' ' << canvas.height << ' ' << before << ' ' << settings << ' ' << picking << editing << int(which);
    if (ground.name == name.str()) {
        canvas.pixels = ground.pixels, texts = ground.texts;
        return;
    }
    canvas.begin(canvas.width, canvas.height);
    const float u = unit, x = LEFT * u, big = (settings ? 78 : 108) * u, small = (settings ? 56 : 78) * u;
    if (settings) {
        const float most = before ? 0.56f : 0.76f, from = 1040 * u, to = std::max(1720 * u, float(canvas.width) * 0.72f);
        std::vector<float> across;
        for (int k = 0; k < canvas.width; k++) {
            const float t = std::clamp((float(k) - from) / (to - from), 0.0f, 1.0f);
            across.push_back((most * (1 - t * t * (3 - 2 * t)) + (before ? 0 : 0.10f)) * 255);
        }
        const float color[3] = {5, 11, 16};
        for (int y = 0; y < canvas.height; y++)
            for (int k = 0; k < canvas.width; k++) {
                uint8_t *p = &canvas.pixels[(size_t(y) * size_t(canvas.width) + size_t(k)) * 4];
                // a little uneven, so that the change has no steps
                const unsigned n = (unsigned(k) * 374761393u + unsigned(y) * 668265263u) * 1274126177u;
                p[0] = uint8_t(color[0]), p[1] = uint8_t(color[1]), p[2] = uint8_t(color[2]), p[3] = uint8_t(across[size_t(k)] + float(n >> 24) / 256);
            }
    }
    Mask m, o;
    m.begin(std::max(0, int(x - 120 * u)), std::max(0, int(top)), std::min(canvas.width, int(x + 1160 * u)), std::min(canvas.height, int(top + 470 * u)));
    o = m;
    std::vector<float> bases;
    float end = 0, low = 0;                     // of the last line
    if (settings) {
        bases = {top + 170 * u}, low = bases[0];
        const char *const title = editing && which == GameMenu::WARP ? "WARP" : editing && which == GameMenu::STORY ? "STORY" : picking ? "CHARACTERS" : editing ? "CHARACTER" : "SETTINGS";
        end = capitals(m, x - 2 * u, low, title, big, small);
        texts.push_back({title, x, low - big, end - x, big * 1.04f});
    } else {
        bases = {top + 222 * u, top + 346 * u}, low = bases[1];
        const float first = capitals(m, x - 6 * u, bases[0], "CHAMPIONS", big, small);
        face(Face::ITALIC).write(m, x + 2 * u, top + 322 * u, "of", {62 * u, 0, 0.012f});
        end = capitals(m, x + 74 * u, low, "NORRATH", big, small);
        texts.push_back({"CHAMPIONS", x, bases[0] - big, first - x, big * 1.04f}), texts.push_back({"of NORRATH", x, low - big, end - x, big * 1.04f});
    }
    vine(o, end + 14 * u, low - 6 * u, (settings ? 0.60f : 0.74f) * u);
    Mask both = m;
    for (size_t i = 0; i < both.cover.size(); i++)
        both.cover[i] = std::max(both.cover[i], o.cover[i]);
    canvas.shade(soft(both, 16 * u), before ? 1 : 1.3f), canvas.shade(soft(both, 3 * u), 0.55f), canvas.glow(soft(m, 34 * u), light(0x2E8C86), 0.22f);
    metal(m, bases, big);
    const Light green = light(0x7FA98F), gold = light(0xF3D9A0);
    canvas.lay(o, [&](int px, int) { return shown(between(green, gold, std::clamp((end + 130 * u - float(px)) / (190 * u), 0.0f, 1.0f)) * 0.95f); });
    if (!settings) {
        const Font::Style s = {std::max(25 * u, 11.5f * smallest), 0.26f, 0.010f};
        Font &f = face(Face::TEXT);
        const std::string t = "REALMS OF EVERQUEST";
        Mask r = f.room(x + 3 * u, top + 404 * u, t, s, int(24 * u) + 3);
        const float wide = f.write(r, x + 3 * u, top + 404 * u, t, s);
        canvas.shade(soft(r, 8 * u), 1);
        const Color c = shown(light(0xA9C9C2) * 0.92f);
        canvas.lay(r, [&](int, int) { return c; });
        texts.push_back({t, x + 3 * u, top + 404 * u - s.size * 0.72f, wide, s.size * 0.8f});
    }
    ground = {name.str(), canvas.pixels, texts};
}

// Names in gold with something beside each, in as many lines as they need. Returns how many; draws only when told to
#ifdef __ANDROID__
const float KEYS = 32;                     // the line with the keys is for fingers, too
#else
const float KEYS = 22;
#endif
enum Does { NOTHING, BACK, TRIANGLE, SQUARE };
struct Fact { std::string name, value; bool file = false; Does does = NOTHING; };
const float LINE = 1.4f;                       // from one of the lines to the next
int drawFacts(const std::vector<Fact> &facts, float x, float last, float size, float wide, bool draw)
{
    const Style a = {Face::ITALIC, size, Ink::GOLD}, b = {Face::TEXT, size};
    const float near = size * 0.5f, apart = size * 2.1f;
    struct Word { float x; int line; std::string value; };
    std::vector<Word> words;
    float at = 0;
    int line = 0;
    for (const Fact &f : facts) {
        const float own = length(f.name, a) + near;
        const std::string value = fitting(f.value, b, std::max(0.0f, f.file ? std::min(wide - own, std::max(wide * 0.45f, size * 18)) : wide - own), f.file);
        const float all = own + length(value, b);
        if (at > 0 && at + all > wide)
            at = 0, line++;
        words.push_back({at, line, value}), at += all + apart;
    }
    for (size_t k = 0; draw && k < facts.size(); k++) {
        const float y = last - float(line - words[k].line) * size * LINE;
        const float own = write(x + words[k].x, y, facts[k].name, a);
        const float all = own + near + write(x + words[k].x + own + near, y, words[k].value, b);
        if (facts[k].does)
            spots.push_back({x + words[k].x - apart / 2, y - size * 1.6f, all + apart, size * 2.6f, facts[k].does, 3});
    }
    return line + 1;
}

void drawFirst(float top, const MenuAbout &about)
{
    const float u = unit, x = LEFT * u, step = 64 * u, more = 16 * u, first = top + 552 * u;      // the chosen line has more room below it
    for (int k = 0; k < ENTRIES; k++) {
        const float y = first + float(k) * step + (k > line ? more : 0);
        const bool here = k == line, can = k == EDIT ? about.good && !about.saved.empty() : k != 0 || about.good;
        spots.push_back({x - 30 * u, y - 48 * u, 490 * u, step, k, 0});
        if (here) {
            const Style s = {Face::TEXT, 62 * u, can ? Ink::CHOSEN : Ink::QUIET, 0, 0.030f};
            const float wide = write(x + 44 * u, y - 2 * u, entries[k], s);
            underline(x + 44 * u, y + 18 * u, wide, 58 * u), lightAt(x + 12 * u, y - 19 * u, 58 * u);
        } else
            write(x + 4 * u, y, entries[k], {Face::TEXT, 46 * u, can ? Ink::PALE : Ink::FAINT});
    }
    // what there is to know: one quiet line, and above it what is wrong
    std::string disc = about.disc;
    if (const size_t dot = disc.rfind('.'); dot != std::string::npos && dot && disc.size() - dot <= 4)
        disc.resize(dot);
    const bool none = about.disc.empty(), day = !about.lastSaved.empty();
    const std::vector<Fact> facts = {{"Disc", none ? "choose an image of your disc" : disc, true}, {day ? "Last saved" : "Saved games", day ? about.lastSaved : about.saves}, {"Controller", about.controllers}};
#ifdef __ANDROID__
    const char *const ownDisc = "You need your own disc of the American version, as a file (.iso). Copy it to this device first.";
#else
    const char *const ownDisc = "You need your own disc of the American version, as a file (.iso). You can also drag the file onto this window.";
#endif
    const std::string wrong = !about.complaint.empty() ? about.complaint : about.good ? "" : none ? ownDisc : about.says;
    const float from = first + float(ENTRIES - 1) * step + more + 20 * u, wide = float(canvas.width) - 2 * x;
    for (float size = px(24, 12.5f);; size *= 0.96f) {
        const Style s = {Face::ITALIC, size * 1.08f, none && about.complaint.empty() ? Ink::PALE : Ink::RED, 0, 0.012f};
        const std::vector<std::string> above = wrapped(wrong, s, std::min(wide, size * 46));
        const int rows = drawFacts(facts, x + 3 * u, 0, size, wide, false);
        const float high = (float(rows) + (above.empty() ? -0.25f : float(above.size()) * 1.05f + 0.25f)) * size * LINE, last = float(canvas.height) - (rows > 1 ? 46 : 64) * u;
        if (last - high < from && size > 3)
            continue;
        drawFacts(facts, x + 3 * u, last, size, wide, true);
        for (size_t k = 0; k < above.size(); k++)
            write(x + 3 * u, last - (float(rows) + 0.25f) * size * LINE - float(above.size() - 1 - k) * s.size * 1.3f, above[k], s);
        break;
    }
}

bool isBox(const std::string &value) { return value == MenuRow::CHECKED || value == MenuRow::UNCHECKED || value == MenuRow::PARTLY; }
void box(float x, float y, const std::string &value, float size, bool here)
{
    const float side = size * 0.72f, thick = size * 0.07f;
    texts.push_back({value, x, y - side, side, side});
    piece("box " + value + " " + std::to_string(size) + (here ? " here" : ""), int(std::lround(x)), int(std::lround(y)), [&](Canvas &c) {
        const int room = int(size * 0.5f) + 3;
        Mask frame;
        frame.begin(-room, -int(size) - room, int(side) + room, room);
        Mask mark = frame;
        stroke(frame, {{0, 0}, {0, -side}, {side, -side}, {side, 0}, {0, 0}, {0, -side * 0.1f}}, thick, thick, thick);
        if (value == MenuRow::CHECKED)
            stroke(mark, {{side * 0.20f, -side * 0.52f}, {side * 0.42f, -side * 0.24f}, {side * 1.06f, -side * 1.12f}}, thick * 1.2f, thick * 2, thick);
        else if (value == MenuRow::PARTLY)
            stroke(mark, {{side * 0.25f, -side * 0.5f}, {side * 0.75f, -side * 0.5f}}, thick * 1.6f, thick * 1.6f, thick * 1.6f);
        Mask both = frame;
        for (size_t i = 0; i < both.cover.size(); i++)
            both.cover[i] = std::max(both.cover[i], mark.cover[i]);
        c.begin(both), c.shade(soft(both, size * 0.12f), 0.8f);
        const Color line = shown(light(here ? 0xFFE2A8 : 0xC9D2CC) * (here ? 1.0f : 0.62f)), tick = shown(light(0xFFC46A) * 1.1f);
        c.lay(frame, [&](int, int) { return line; }), c.lay(mark, [&](int, int) { return tick; });
    });
}

void drawSettings(float top, const MenuAbout &now)
{
    const float u = unit, x = LEFT * u, edge = float(canvas.width) - 50 * u;
    // the pages, by their names
    float size = px(32, 13.5f);
    auto apart = [&] { return size * 1.5f; };
    std::vector<std::string> names;
    if (picking)
        names.push_back(picks.name);
    for (size_t k = 0; editing && k < more.size(); k++)
        names.push_back(more[k].name);
    for (size_t k = 0; ownPage() && k < pages.size(); k++)
        names.push_back(pages[k].name);
    auto all = [&] { float n = 0; for (const std::string &p : names) n += length(p, {Face::TEXT, size}) + apart(); return n - apart(); };
    while (x + all() > edge && size > 2)
        size *= 0.95f;
    float at = x + 4 * u;
    for (size_t k = 0; k < names.size(); k++) {
        const bool here = int(k) == page;
        const float y = top + 262 * u, wide = write(at, y, names[k], {Face::TEXT, size, here ? Ink::PAGE : Ink::QUIET});
        if (here)
            underline(at, y + size * 0.42f, wide * 0.8f, size);
        spots.push_back({at - apart() / 2, y - size * 1.2f, wide + apart(), size * 1.9f, int(k), 2});
        at += wide + apart();
    }
    struct Row { std::string name, value, about, longest; };
    std::vector<Row> items;
    if (ownPage())
        for (const Item &i : pages[size_t(page)].items) {
            Row r = {i.name, named(i, i.choices[size_t(place(i))], now), explained(i, now), ""};
            for (const Choice &c : i.choices)
                if (const std::string t = named(i, c, now); length(t, {}) > length(r.longest, {}))
                    r.longest = t;
            items.push_back(r);
        }
    else
        for (const MenuRow &r : morePage().rows)
            items.push_back({r.name, r.value, r.about, r.value});
    const float step = std::min(58 * u, (float(canvas.height) - top - 590 * u) / float(std::max<size_t>(items.size(), 1)));      // a long page stands closer
    // as large as fits: the longest name and the longest value of the page
    Style plain = {Face::TEXT, px(35, 13.5f)}, chosen = {Face::TEXT, 0, Ink::CHOSEN, 0, 0.018f};
    float value = 0, end = 0;
    for (;; plain.size *= 0.95f) {
        chosen.size = plain.size * 1.17f;
        float names = 0, values = 0;
        for (const Row &i : items)
            names = std::max(names, length(i.name, chosen)), values = std::max(values, length(i.longest, plain));
        value = std::max(x + 44 * u + names + plain.size * 2.2f, x + 400 * u), end = value + std::max(values, (ownPage() ? 300 : 520) * u) + plain.size * 0.9f;
        if ((end + plain.size * 0.5f < edge && plain.size * 1.3f < step) || plain.size < 2)
            break;
    }
    float y = top + 352 * u;
    const int own = int(items.size());
    for (int k = 0; k < count(); k++, y += step) {
        const bool here = k == line;
        y += k == own ? step * 0.34f : 0;
        spots.push_back({x - 30 * u, y - step * 0.68f, end + plain.size - x + 30 * u, step, k, 0});
        const std::string name = k < own ? items[size_t(k)].name : k == own && saveLine() ? "Save the game" : k == own && ownPage() ? "Everything as on the PS2" : before ? "Back" : "Back to the game";
        if (here) {
            const float wide = write(x + 44 * u, y + 2 * u, name, chosen);
            underline(x + 44 * u, y + chosen.size * 0.36f, wide, chosen.size, k < own ? value - plain.size * 1.35f - (x + 44 * u + wide) : 1e9f), lightAt(x + 12 * u, y + 2 * u - chosen.size * 0.28f, chosen.size);
        } else
            write(x + 4 * u, y, name, plain);
        if (k >= own)
            continue;
        Style s = plain, arrow = {Face::TEXT, plain.size * 1.25f, here ? Ink::GOLD : Ink::QUIET};
        s.ink = here ? Ink::PAGE : Ink::PALE;
        if (isBox(items[size_t(k)].value)) {
            box(value, y, items[size_t(k)].value, plain.size, here);
            continue;
        }
        write(value, y, items[size_t(k)].value, s);
        if (picking || (which == GameMenu::WARP && editing && items[size_t(k)].value.empty()))
            continue;
        const float before = value - plain.size * 0.95f, half = plain.size;
        write(before, y, "\u2039", arrow), write(end, y, "\u203A", arrow);
        spots.push_back({before - half * 0.7f, y - step * 0.68f, half * 1.7f, step, k, -1}), spots.push_back({end - half * 0.7f, y - step * 0.68f, half * 1.7f, step, k, 1});
    }
    // what the line is about, and the keys
    const float from = y - step + 44 * u, last = float(canvas.height) - 52 * u, wide = std::min(float(canvas.width) - 2 * x, std::max(1060 * u, end - x));
    const std::string about = line < own ? items[size_t(line)].about : line == own && saveLine() ? now.told : line == own && ownPage() ? "Sets the picture, the camera, the balance and the sound to what comes closest to the original. Window or whole screen stays." : "";
    std::vector<Fact> keys = {{"Change", "left, right"}, {"Another page", "L1, R1 or Q, E"}, {"Back", "Circle or Esc", false, BACK}};
    if (picking)
        keys = {{"Choose", "Cross or Enter"}, {"Back", "Circle or Esc", false, BACK}};
    else if (editing && which == GameMenu::WARP)
        keys = {{"Go there", "Cross or Enter"}, {"Another act", "L1, R1 or Q, E"}, {"Back", "Circle or Esc", false, BACK}, {"Story", "Triangle or I", false, TRIANGLE}};
    else if (editing && which == GameMenu::STORY)
        keys = {{"Check or uncheck", "Cross or Enter"}, {"Another act", "L1, R1 or Q, E"}, {"Back", "Circle or Esc", false, BACK}, {"Warp", "Triangle or I", false, TRIANGLE}};
    const float across = float(canvas.width) - 2 * x;
    if (!before && !picking) {
        if (ownPage())
            keys.push_back({"Warp", "Triangle or I", false, TRIANGLE});
        if (!editing || which != GameMenu::CHARACTER)
            keys.push_back({"Character", "Square or K", false, SQUARE});
        if (drawFacts(keys, 0, 0, px(KEYS, 12.5f), across, false) > 1) {   // a second line would cost the room of all of them
            for (Fact &f : keys)
                f.value.clear();
            if (drawFacts(keys, 0, 0, px(KEYS, 12.5f), across, false) > 1)
                keys.resize(3);
        }
    }
    for (float k = 1;; k *= 0.94f) {
        const Style s = {Face::ITALIC, px(28, 13.5f) * k, Ink::PALE, 0, 0.012f};
        const std::vector<std::string> lines = wrapped(about, s, wide);
        const float small = px(KEYS, 12.5f) * k, high = float(lines.size()) * s.size * 1.3f;
        const int rows = drawFacts(keys, x + 3 * u, last, small, across, false);
        const bool both = from + high + float(rows) * small * LINE <= last + small * 0.3f;
        if (!both && k > (from + high > float(canvas.height) - 12 * u ? 0.1f : 0.8f))
            continue;
        for (size_t n = 0; n < lines.size(); n++)
            write(x + 4 * u, from + float(n) * s.size * 1.3f + s.size * 0.9f, lines[n], s);
        if (both)                               // in a very low window the keys are left out
            drawFacts(keys, x + 3 * u, last, small, across, true);
        break;
    }
}
}  // namespace

void settingsSave()
{
    changed = redraw = true;
    std::ofstream out(file);
    for (const Page &p : pages)
        for (const Item &i : p.items)
            out << i.key << " = " << *i.value << "\n";
}

void settingsLoad(const std::string &name)
{
    file = name;
    std::ifstream in(file);
    for (std::string l; std::getline(in, l);) {
        std::istringstream words(l);
        std::string key, equals;
        int value;
        if (words >> key >> equals >> value)
            for (const Page &p : pages)
                for (const Item &i : p.items)
                    if (key == i.key && std::any_of(i.choices.begin(), i.choices.end(), [&](const Choice &c) { return c.value == value; }))
                        *i.value = value;
    }
}
bool settingsChanged() { return std::exchange(changed, false); }

void menuOpen(bool beforeGame, int at) { picking = editing = false, which = GameMenu::CHARACTER, page = std::min(page, int(pages.size()) - 1), open = redraw = true, before = beforeGame, settings = !beforeGame, line = first = at; }
void menuOpenEditor(GameMenu w, int p) { menuOpen(false), editing = true, which = w, page = p; }
bool menuIsEditor() { return open && editing; }
GameMenu menuWhich() { return which; }
void menuClose() { open = false; }
bool menuIsOpen() { return open; }
MenuChange menuChange() { return asked; }

bool menuLight(float &x, float &y)
{
    if (!open || !lit)
        return false;
    return x = lightX, y = lightY, true;
}
const std::vector<MenuText> &menuTexts() { return texts; }
const std::vector<MenuText> &menuVines() { return vines; }

MenuWish menuInput(const MenuInput &in, const MenuAbout &about)
{
    if (!open)
        return MenuWish::NOTHING;
    know(about);
    if (!open)
        return MenuWish::CLOSED;
    const int was = line;
    int side = 0;
    bool choose = in.choose, hit = false, back = in.back;
    if (in.x >= 0 || in.click)
        for (const Spot &p : spots)
            if (in.x >= p.x && in.x < p.x + p.w && in.y >= p.y && in.y < p.y + p.h) {      // the later ones lie over the others
                if (p.side == 2) {
                    if (in.click)
                        return toPage(p.line), MenuWish::NOTHING;
                } else if (p.side == 3) {
                    if (in.click && p.line != BACK)
                        return asked = {0, 0, p.line == SQUARE}, MenuWish::OTHER;
                    back |= in.click;
                } else
                    line = p.line, side = p.side, hit = true;
            }
    if (in.click)
        choose = hit;
    MenuInput still = in;
    still.x = -1;
    if (still.any() || line != was)             // a mouse that only moves over the same line changes nothing
        redraw = true;
    if (in.up || in.down)
        line = (line + (in.down ? 1 : count() - 1)) % count();
    if (settings) {
        const int own = rows();
        if (in.previous || in.next)
            return toPage(page + (in.next ? 1 : -1)), MenuWish::NOTHING;
        if (back || (choose && line == count() - 1)) {
            settings = picking = false;
            if (!before)
                return open = false, MenuWish::CLOSED;
            line = first;
        } else if (picking) {
            if (choose && line < own)
                return asked = {0, line, 0}, MenuWish::EDIT;
        } else if (choose && line == own)
            return saveLine() ? MenuWish::SAVE : (original(), MenuWish::NOTHING);
        else if (line < own && !ownPage() && (in.left || in.right || choose))
            return asked = {page, line, in.left || (in.click && side < 0) ? -1 : in.right || (in.click && side > 0) ? 1 : 0}, MenuWish::CHANGE;
        else if (line < own && (in.left || in.right || choose))
            change(in.left || (in.click && side < 0) ? -1 : 1);
        return MenuWish::NOTHING;
    }
    if (!choose)
        return MenuWish::NOTHING;
    first = line;
    switch (line) {
    case 0: return about.good ? MenuWish::PLAY : MenuWish::DISC;
    case 1: return MenuWish::DISC;
    case 2: settings = true, line = 0; break;
    case EDIT:
        if (about.good && !about.saved.empty())
            settings = picking = true, which = GameMenu::CHARACTER, line = page = 0;
        break;
    case 4: return MenuWish::FOLDER;
    case 5: return MenuWish::QUIT;
    }
    return MenuWish::NOTHING;
}

const std::vector<uint8_t> &menuPicture(int width, int height, const MenuAbout &about, bool &fresh)
{
    static MenuAbout told;
    know(about);
    if (!open)
        return fresh = false, canvas.pixels;
    width = std::max(width, 1), height = std::max(height, 1);
    fresh = redraw || width != drawnWidth || height != drawnHeight || told != about;
    if (!fresh)
        return canvas.pixels;
    redraw = false, drawnWidth = width, drawnHeight = height, told = about, drawings++;
    spots.clear(), texts.clear(), vines.clear(), lit = false;
    canvas.left = canvas.top = 0, canvas.width = width, canvas.height = height;
    unit = std::min(float(height) / 1080, float(width) / (settings ? 1180 : 1250));
    smallest = std::min({1.0f, float(width) / 400, float(height) / 440});
    const float top = (float(height) - 1080 * unit) * 0.2f;           // in a narrow window there is room above and below
    drawGround(top);
    if (settings)
        drawSettings(top, about);
    else
        drawFirst(top, about);
    forgetOld();
    return canvas.pixels;
}
