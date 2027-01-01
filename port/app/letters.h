// A reader for TrueType fonts, just large enough for the program's own menus, and the three typefaces that are part of the program (port/app/fonts, Open Font License).
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// How much of each pixel something covers, 0 to 1; its upper left corner is at left, top
struct Mask {
    int left = 0, top = 0, width = 0, height = 0;
    std::vector<float> cover;

    void begin(int x0, int y0, int x1, int y1);     // all empty
    bool has(int x, int y) const { return x >= left && y >= top && x < left + width && y < top + height; }
    float &at(int x, int y) { return cover[size_t(y - top) * size_t(width) + size_t(x - left)]; }
    float at(int x, int y) const { return cover[size_t(y - top) * size_t(width) + size_t(x - left)]; }
};

class Font {
public:
    struct Point { float x, y; };
    typedef std::vector<std::vector<Point>> Outline;        // closed lines; y goes up, in units of the font
    struct Style {
        float size = 16;        // of the em, in pixels
        float apart = 0;        // what is added after every letter, in parts of the size
        float weight = 0;       // how much bolder, in parts of the size
    };

    Font(const uint8_t *data, size_t size);         // the data has to stay; whatever is in it, nothing outside is read
    bool good() const { return units > 0; }

    int glyph(uint32_t letter) const;               // 0: the font does not have it
    float advance(int glyph) const;                 // in units of the font, as the next two
    float kern(int left, int right) const;
    Outline outline(int glyph) const;
    float unitsPerEm() const { return float(units); }

    // The glyphs of a text, with accents put together, ligatures, and figures as high as capitals
    std::vector<int> glyphs(const std::string &text, bool ligatures = true) const;
    float length(const std::string &text, const Style &s) const;
    // Adds a text to what is there already, as far as the mask reaches; x, y: where its first letter stands. Returns its length
    float write(Mask &to, float x, float y, const std::string &text, const Style &s);
    // The smallest mask that takes the whole text, with `room` more at each side
    Mask room(float x, float y, const std::string &text, const Style &s, int room) const;

private:
    struct Table { size_t at = 0, size = 0; };
    const uint8_t *data;
    size_t size;
    int units = 0, count = 0, metrics = 0;
    bool longPlaces = false;
    Table glyf, loca, hmtx, cmap;
    size_t map = 0;                                 // the chosen part of cmap
    std::vector<size_t> pairs;                      // the tables for two letters side by side that belong to kerning
    std::vector<size_t> pairLists;                  // where in `pairs` each list begins: of a list only the first table counts that knows the letters
    std::vector<size_t> joined;                     // the tables of ligatures
    std::vector<size_t> figures;                    // the tables that put figures of one height in the place of others
    size_t oldPairs = 0;                            // the older table `kern`
    struct Drawn { int x, y, width, height; std::vector<uint8_t> cover; };
    std::unordered_map<uint64_t, Drawn> drawn;
    size_t drawnBytes = 0;
    mutable std::unordered_map<uint32_t, float> kerned;

    unsigned u8(size_t at) const { return at < size ? data[at] : 0; }
    unsigned u16(size_t at) const { return u8(at) << 8 | u8(at + 1); }
    int s16(size_t at) const { return int16_t(u16(at)); }
    uint32_t u32(size_t at) const { return uint32_t(u16(at)) << 16 | u16(at + 2); }
    Table table(const char *name) const;
    std::vector<size_t> tablesOf(size_t layout, const char *feature, unsigned kind, std::vector<size_t> *lists) const;
    int covered(size_t table, int glyph) const;     // its number in a coverage table, -1: not in it
    int classOf(size_t table, int glyph) const;
    float pair(size_t table, int left, int right, bool &known) const;
    void add(Outline &to, int glyph, float a, float b, float c, float d, float x, float y, int depth, int &parts) const;
    const Drawn &draw(int glyph, float size, float weight, int shift);
};

// The line around a shape moved outwards by `by`
void embolden(Font::Outline &o, float by);
// The exact share of each pixel that lies inside; scale: pixels for a unit, x, y: where 0, 0 lies
void fillOutline(Mask &to, const Font::Outline &o, float scale, float x, float y);

enum class Face { TITLE, TEXT, ITALIC };
Font &face(Face f);

std::vector<uint32_t> readUtf8(const std::string &text);        // accents that follow their letter are joined to it, as the names of files on a Mac have them
std::string writeUtf8(const std::vector<uint32_t> &letters);
