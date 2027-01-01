#include "letters.h"

#include <algorithm>
#include <cmath>
#include <cstring>

// ---------------------------------------------------------------- the three files, as part of the program
// The paths are seen from the project's folder, as those of #include (-I.)
#if defined(__APPLE__)
#define FONT_PLACE ".section __TEXT,__const\n"
#define FONT_HIDE ".private_extern "
#elif defined(_WIN32)
#define FONT_PLACE ".section .rdata,\"dr\"\n"
#define FONT_HIDE ".globl "                     // a second time, which changes nothing
#else
#define FONT_PLACE ".section .rodata,\"a\",%progbits\n"
#define FONT_HIDE ".hidden "
#endif
// The length is a number beside it, not a name at the end: a linker may move what has names of its own
#define FONT(name, file) \
    asm(FONT_PLACE ".globl " #name "\n" FONT_HIDE #name "\n.p2align 4\n" #name ":\n1: .incbin \"port/app/fonts/" file "\"\n2: .byte 0\n" \
        ".globl " #name "_size\n" FONT_HIDE #name "_size\n.p2align 2\n" #name "_size: .long 2b - 1b\n.text\n"); \
    extern const uint8_t name[] asm(#name); \
    extern const uint32_t name##_size asm(#name "_size");

FONT(faydark_font_title, "LibreCaslonDisplay-Regular.ttf")
FONT(faydark_font_text, "SortsMillGoudy-Regular.ttf")
FONT(faydark_font_italic, "SortsMillGoudy-Italic.ttf")

Font &face(Face f)
{
    static Font title(faydark_font_title, faydark_font_title_size), text(faydark_font_text, faydark_font_text_size), italic(faydark_font_italic, faydark_font_italic_size);
    return f == Face::TITLE ? title : f == Face::TEXT ? text : italic;
}

// ---------------------------------------------------------------- texts
namespace {
// An accent that stands behind its letter, and the letter that both are together
struct Accent { uint32_t mark; const char *from; const char32_t *to; };
const Accent accents[] = {
    {0x300, "AEIOUaeiouNn", U"ÀÈÌÒÙàèìòùǸǹ"}, {0x301, "AEIOUYaeiouyCcLlNnRrSsZz", U"ÁÉÍÓÚÝáéíóúýĆćĹĺŃńŔŕŚśŹź"}, {0x302, "AEIOUaeiouCcGgHhJjSsWwYy", U"ÂÊÎÔÛâêîôûĈĉĜĝĤĥĴĵŜŝŴŵŶŷ"},
    {0x303, "ANOanoIiUu", U"ÃÑÕãñõĨĩŨũ"}, {0x304, "AaEeIiOoUu", U"ĀāĒēĪīŌōŪū"}, {0x306, "AaEeGgIiOoUu", U"ĂăĔĕĞğĬĭŎŏŬŭ"}, {0x307, "CcEeGgIZz", U"ĊċĖėĠġİŻż"},
    {0x308, "AEIOUaeiouyY", U"ÄËÏÖÜäëïöüÿŸ"}, {0x30A, "AaUu", U"ÅåŮů"}, {0x30B, "OoUu", U"ŐőŰű"}, {0x30C, "CcDdEeNnRrSsTtZz", U"ČčĎďĚěŇňŘřŠšŤťŽž"},
    {0x327, "CcGKkLlNnRrSsTt", U"ÇçĢĶķĻļŅņŖŗŞşŢţ"}, {0x328, "AaEeIiUu", U"ĄąĘęĮįŲų"},
};
bool isMark(uint32_t c) { return c >= 0x300 && c < 0x370; }
}  // namespace

std::vector<uint32_t> readUtf8(const std::string &t)
{
    std::vector<uint32_t> out;
    for (size_t i = 0; i < t.size();) {
        const unsigned first = (unsigned char)t[i++];
        const int more = first < 0x80 ? 0 : first >= 0xC2 && first < 0xE0 ? 1 : first >= 0xE0 && first < 0xF0 ? 2 : first >= 0xF0 && first < 0xF5 ? 3 : -1;
        uint32_t c = more < 0 ? 0xFFFD : more == 0 ? first : first & (0x3Fu >> more);
        for (int k = 0; k < more; k++) {
            if (i >= t.size() || ((unsigned char)t[i] & 0xC0) != 0x80) {
                c = 0xFFFD;
                break;
            }
            c = c << 6 | ((unsigned char)t[i++] & 0x3F);
        }
        if (isMark(c) && !out.empty()) {
            bool joined = false;
            for (const Accent &a : accents)
                if (a.mark == c && out.back() && out.back() < 0x80)
                    if (const char *p = std::strchr(a.from, int(out.back())))
                        out.back() = uint32_t(a.to[p - a.from]), joined = true;
            if (joined)
                continue;
        }
        out.push_back(c);
    }
    return out;
}

std::string writeUtf8(const std::vector<uint32_t> &letters)
{
    std::string t;
    for (const uint32_t c : letters)
        if (c < 0x80)
            t += char(c);
        else if (c < 0x800)
            t += char(0xC0 | c >> 6), t += char(0x80 | (c & 63));
        else if (c < 0x10000)
            t += char(0xE0 | c >> 12), t += char(0x80 | (c >> 6 & 63)), t += char(0x80 | (c & 63));
        else
            t += char(0xF0 | (c >> 18 & 7)), t += char(0x80 | (c >> 12 & 63)), t += char(0x80 | (c >> 6 & 63)), t += char(0x80 | (c & 63));
    return t;
}

// ---------------------------------------------------------------- the font's tables
Font::Table Font::table(const char *name) const
{
    for (unsigned i = 0, n = u16(4); i < n; i++)
        if (const size_t at = 12 + 16 * size_t(i); at + 16 <= size && !std::memcmp(data + at, name, 4)) {
            const Table t = {u32(at + 8), u32(at + 12)};
            return t.at < size ? Table{t.at, std::min(t.size, size - t.at)} : Table{};
        }
    return {};
}

Font::Font(const uint8_t *d, size_t n) : data(d), size(n)
{
    const Table head = table("head"), maxp = table("maxp"), hhea = table("hhea");
    glyf = table("glyf"), loca = table("loca"), hmtx = table("hmtx"), cmap = table("cmap");
    if (!head.size || !maxp.size || !hhea.size || !glyf.size || !loca.size || !hmtx.size || !cmap.size)
        return;
    units = int(u16(head.at + 18)), longPlaces = u16(head.at + 50) != 0, count = int(u16(maxp.at + 4)), metrics = int(u16(hhea.at + 34));
    // the letters' numbers: Unicode, all of it if there is such a table
    int best = 0;
    for (unsigned i = 0, k = u16(cmap.at + 2); i < k; i++) {
        const size_t e = cmap.at + 4 + 8 * size_t(i), at = cmap.at + u32(e + 4);
        const unsigned platform = u16(e), kind = u16(at);
        if (platform != 0 && platform != 3)
            continue;
        if (const int worth = kind == 12 ? 2 : kind == 4 ? 1 : 0; worth > best)
            best = worth, map = at;
    }
    if (const Table t = table("GPOS"); t.size)
        pairs = tablesOf(t.at, "kern", 2, &pairLists);
    if (const Table t = table("GSUB"); t.size)
        joined = tablesOf(t.at, "liga", 4, nullptr), figures = tablesOf(t.at, "lnum", 1, nullptr);
    if (const Table t = table("kern"); t.size && pairs.empty() && u16(t.at) == 0 && u16(t.at + 2) && (u16(t.at + 8) >> 8) == 0)
        oldPairs = t.at + 4;
}

int Font::glyph(uint32_t c) const
{
    if (!map)
        return 0;
    unsigned g = 0;
    if (u16(map) == 12) {
        uint32_t low = 0, high = std::min<uint32_t>(u32(map + 12), uint32_t(size / 12));
        while (low < high) {
            const uint32_t m = (low + high) / 2;
            const size_t e = map + 16 + 12 * size_t(m);
            if (c < u32(e))
                high = m;
            else if (c > u32(e + 4))
                low = m + 1;
            else {
                g = u32(e + 8) + (c - u32(e));
                break;
            }
        }
    } else if (c < 0x10000) {
        const size_t n = u16(map + 6) & ~1u, ends = map + 14, starts = ends + n + 2, adds = starts + n, places = adds + n;
        for (size_t i = 0; i < n; i += 2)
            if (c <= u16(ends + i)) {
                if (const unsigned from = u16(starts + i); c >= from) {
                    const unsigned place = u16(places + i);
                    g = place ? u16(places + i + place + 2 * (c - from)) : c;
                    if (g || !place)
                        g = (g + u16(adds + i)) & 0xFFFF;
                }
                break;
            }
    }
    return g < unsigned(count) ? int(g) : 0;
}

float Font::advance(int g) const
{
    return metrics > 0 && g >= 0 ? float(u16(hmtx.at + 4 * size_t(std::min(g, metrics - 1)))) : 0;
}

// The tables of one kind that a feature of the Latin script uses. A list (lookup) may point to them through another table, when they lie far away.
std::vector<size_t> Font::tablesOf(size_t layout, const char *feature, unsigned kind, std::vector<size_t> *lists) const
{
    const size_t scripts = layout + u16(layout + 4), features = layout + u16(layout + 6), lookups = layout + u16(layout + 8);
    size_t script = 0;
    for (unsigned i = 0, n = u16(scripts); i < n; i++) {
        const size_t e = scripts + 2 + 6 * size_t(i);
        if (u32(e) == 0x6C61746E || (u32(e) == 0x44464C54 && !script))     // latn, DFLT
            script = scripts + u16(e + 4);
    }
    if (!script || !u16(script))
        return {};
    const size_t language = script + u16(script);
    std::vector<unsigned> wanted;
    for (unsigned i = 0, n = u16(language + 4); i < n; i++) {
        const size_t e = features + 2 + 6 * size_t(u16(language + 6 + 2 * size_t(i)));
        if (e + 6 > size || std::memcmp(data + e, feature, 4))
            continue;
        const size_t f = features + u16(e + 4);
        for (unsigned k = 0, m = u16(f + 2); k < m; k++)
            wanted.push_back(u16(f + 4 + 2 * size_t(k)));
    }
    std::sort(wanted.begin(), wanted.end());
    wanted.erase(std::unique(wanted.begin(), wanted.end()), wanted.end());
    std::vector<size_t> out;
    for (const unsigned w : wanted) {
        if (w >= u16(lookups))
            continue;
        const size_t l = lookups + u16(lookups + 2 + 2 * size_t(w));
        const unsigned type = u16(l), far = kind == 2 ? 9 : 7;           // one number in GPOS, another in GSUB
        if (lists)
            lists->push_back(out.size());
        for (unsigned k = 0, m = u16(l + 4); k < m; k++) {
            size_t t = l + u16(l + 6 + 2 * size_t(k));
            unsigned its = type;
            if (type == far)
                its = u16(t + 2), t += u32(t + 4);
            if (its == kind && t < size)
                out.push_back(t);
        }
    }
    return out;
}

int Font::covered(size_t t, int g) const
{
    const unsigned form = u16(t);
    int low = 0, high = int(u16(t + 2));
    while (low < high) {
        const int m = (low + high) / 2;
        const size_t e = t + 4 + size_t(m) * (form == 1 ? 2 : 6);
        const int from = int(u16(e)), to = form == 1 ? from : int(u16(e + 2));
        if (g < from)
            high = m;
        else if (g > to)
            low = m + 1;
        else
            return form == 1 ? m : int(u16(e + 4)) + g - from;
    }
    return -1;
}

int Font::classOf(size_t t, int g) const
{
    if (u16(t) == 1) {
        const int from = int(u16(t + 2));
        return g >= from && g < from + int(u16(t + 4)) ? int(u16(t + 6 + 2 * size_t(g - from))) : 0;
    }
    int low = 0, high = int(u16(t + 2));
    while (low < high) {
        const int m = (low + high) / 2;
        const size_t e = t + 4 + 6 * size_t(m);
        if (g < int(u16(e)))
            high = m;
        else if (g > int(u16(e + 2)))
            low = m + 1;
        else
            return int(u16(e + 4));
    }
    return 0;
}

// How far the right letter moves, as the table says; known: it says something about the two
float Font::pair(size_t t, int left, int right, bool &known) const
{
    const int at = covered(t + u16(t + 2), left);
    if (at < 0)
        return 0;
    const unsigned first = u16(t + 4), second = u16(t + 6);
    const size_t a = 2 * size_t(__builtin_popcount(first & 0xFF)), b = 2 * size_t(__builtin_popcount(second & 0xFF)), before = 2 * size_t(__builtin_popcount(first & 3));
    auto value = [&](size_t v) { return first & 4 ? float(s16(v + before)) : 0.0f; };
    if (u16(t) == 1) {
        const size_t set = t + u16(t + 10 + 2 * size_t(at));
        int low = 0, high = int(u16(set));
        while (low < high) {
            const int m = (low + high) / 2;
            const size_t e = set + 2 + size_t(m) * (2 + a + b);
            if (const int r = int(u16(e)); right < r)
                high = m;
            else if (right > r)
                low = m + 1;
            else
                return known = true, value(e + 2);
        }
        return 0;
    }
    if (u16(t) != 2)
        return 0;
    const int l = classOf(t + u16(t + 8), left), r = classOf(t + u16(t + 10), right);
    if (l >= int(u16(t + 12)) || r >= int(u16(t + 14)))
        return 0;
    return known = true, value(t + 16 + (size_t(l) * u16(t + 14) + size_t(r)) * (a + b));
}

float Font::kern(int left, int right) const
{
    if (pairs.empty() && !oldPairs)
        return 0;
    const auto [there, added] = kerned.try_emplace(uint32_t(left) << 16 | uint32_t(right), 0.0f);
    if (!added)
        return there->second;
    float sum = 0;
    if (oldPairs) {
        int low = 0, high = int(u16(oldPairs + 6));
        const uint32_t both = uint32_t(left) << 16 | uint32_t(right);
        while (low < high) {
            const int m = (low + high) / 2;
            const size_t e = oldPairs + 14 + 6 * size_t(m);
            if (both < u32(e))
                high = m;
            else if (both > u32(e))
                low = m + 1;
            else {
                sum = float(s16(e + 4));
                break;
            }
        }
    }
    for (size_t i = 0; i < pairLists.size(); i++)
        for (size_t k = pairLists[i], end = i + 1 < pairLists.size() ? pairLists[i + 1] : pairs.size(); k < end; k++)
            if (bool known = false; sum += pair(pairs[k], left, right, known), known)
                break;
    return there->second = sum;
}

std::vector<int> Font::glyphs(const std::string &text, bool ligatures) const
{
    std::vector<int> g;
    for (const uint32_t c : readUtf8(text)) {
        int n = glyph(c);
        if (c >= '0' && c <= '9')
            for (const size_t t : figures)
                if (const int at = covered(t + u16(t + 2), n); at >= 0) {
                    const int other = u16(t) == 1 ? (n + int(u16(t + 4))) & 0xFFFF : at < int(u16(t + 4)) ? int(u16(t + 6 + 2 * size_t(at))) : n;
                    n = other < count ? other : n;
                    break;
                }
        if (n || !isMark(c))                        // an accent without a letter for both is left out
            g.push_back(n ? n : glyph('?'));
    }
    for (size_t i = 0; ligatures && i < g.size(); i++)
        for (const size_t t : joined) {
            const int at = covered(t + u16(t + 2), g[i]);
            if (at < 0 || at >= int(u16(t + 4)))
                continue;
            const size_t set = t + u16(t + 6 + 2 * size_t(at));
            bool found = false;
            for (unsigned k = 0, n = u16(set); k < n && !found; k++) {          // the longest come first
                const size_t l = set + u16(set + 2 + 2 * size_t(k)), parts = u16(l + 2);
                found = parts > 1 && parts <= g.size() - i && int(u16(l)) < count;
                for (size_t p = 1; p < parts && found; p++)
                    found = g[i + p] == int(u16(l + 2 + 2 * p));
                if (found)
                    g[i] = int(u16(l)), g.erase(g.begin() + long(i) + 1, g.begin() + long(i + parts));
            }
            if (found)
                break;
        }
    return g;
}

// ---------------------------------------------------------------- outlines
// A glyph put together from others: each with its own size and place
void Font::add(Outline &to, int g, float a, float b, float c, float d, float dx, float dy, int depth, int &parts) const
{
    if (g < 0 || g >= count || depth > 5 || ++parts > 64)
        return;
    const size_t from = longPlaces ? u32(loca.at + 4 * size_t(g)) : 2 * size_t(u16(loca.at + 2 * size_t(g))), end = longPlaces ? u32(loca.at + 4 * size_t(g) + 4) : 2 * size_t(u16(loca.at + 2 * size_t(g) + 2));
    if (end <= from || end > glyf.size)
        return;
    size_t p = glyf.at + from;
    const size_t last = glyf.at + end;
    const int lines = s16(p);
    p += 10;
    if (lines < 0) {
        for (unsigned flags = 0x20; flags & 0x20 && p < last;) {
            flags = u16(p);
            const int part = int(u16(p + 2));
            p += 4;
            float x = 0, y = 0;
            if (flags & 1)
                x = float(s16(p)), y = float(s16(p + 2)), p += 4;
            else
                x = float(int8_t(u8(p))), y = float(int8_t(u8(p + 1))), p += 2;
            if (!(flags & 2))                       // the numbers of two points that are to meet, which no font here uses
                x = y = 0;
            auto part14 = [&] { const float v = float(s16(p)) / 16384; p += 2; return v; };
            float k = 1, l = 0, m = 0, n = 1;
            if (flags & 8)
                k = n = part14();
            else if (flags & 0x40)
                k = part14(), n = part14();
            else if (flags & 0x80)
                k = part14(), l = part14(), m = part14(), n = part14();
            add(to, part, k * a + l * c, k * b + l * d, m * a + n * c, m * b + n * d, x * a + y * c + dx, x * b + y * d + dy, depth + 1, parts);
        }
        return;
    }
    std::vector<int> ends;
    for (int i = 0; i < lines; i++, p += 2)
        ends.push_back(int(u16(p)));
    const size_t points = ends.empty() ? 0 : size_t(ends.back()) + 1;
    p += 2 + u16(p);
    std::vector<uint8_t> flags;
    while (flags.size() < points && p < last) {
        const unsigned f = u8(p++);
        flags.push_back(uint8_t(f));
        if (f & 8)
            for (unsigned r = u8(p++); r && flags.size() < points; r--)
                flags.push_back(uint8_t(f));
    }
    if (flags.size() < points)
        return;
    std::vector<Point> at(points);
    for (int axis = 0; axis < 2; axis++) {
        const unsigned small = axis ? 4 : 2, same = axis ? 0x20 : 0x10;
        int v = 0;
        for (size_t i = 0; i < points; i++) {
            if (flags[i] & small)
                v += flags[i] & same ? int(u8(p)) : -int(u8(p)), p++;
            else if (!(flags[i] & same))
                v += s16(p), p += 2;
            (axis ? at[i].y : at[i].x) = float(v);
        }
    }
    const bool turned = a * d - b * c < 0;          // a mirrored part would run the other way round
    size_t first = 0;
    for (const int e : ends) {
        if (e < int(first) || size_t(e) >= points)
            return;
        const size_t n = size_t(e) - first + 1;
        auto on = [&](size_t i) { return (flags[first + i % n] & 1) != 0; };
        auto point = [&](size_t i) { const Point q = at[first + i % n]; return Point{q.x * a + q.y * c + dx, q.x * b + q.y * d + dy}; };
        auto middle = [](Point q, Point r) { return Point{(q.x + r.x) / 2, (q.y + r.y) / 2}; };
        // between two points beside the line there is one on it, halfway
        size_t start = 0;
        while (start < n && !on(start))
            start++;
        std::vector<Point> line;
        Point now = start < n ? point(start) : middle(point(0), point(n - 1));
        if (start == n)
            start = n - 1;
        line.push_back(now);
        for (size_t i = 1; i <= n && n > 1; i++) {
            const Point q = point(start + i);
            if (on(start + i)) {
                line.push_back(now = q);
                continue;
            }
            const Point to2 = i == n ? line[0] : on(start + i + 1) ? point(start + i + 1) : middle(q, point(start + i + 1));
            const int steps = std::clamp(int(std::sqrt(std::hypot(now.x - 2 * q.x + to2.x, now.y - 2 * q.y + to2.y) / float(units) * 900)) + 1, 2, 30);    // never more than a tenth of a pixel beside the curve, at 300 pixels
            for (int s = 1; s <= steps; s++) {
                const float t = float(s) / float(steps), o = 1 - t;
                line.push_back({o * o * now.x + 2 * o * t * q.x + t * t * to2.x, o * o * now.y + 2 * o * t * q.y + t * t * to2.y});
            }
            now = to2;
            if (i < n && on(start + i + 1))
                i++;
        }
        if (turned)
            std::reverse(line.begin(), line.end());
        if (line.size() > 2)
            to.push_back(std::move(line));
        first = size_t(e) + 1;
    }
}

Font::Outline Font::outline(int g) const
{
    Outline o;
    int parts = 0;
    if (good())
        add(o, g, 1, 0, 0, 1, 0, 0, 0, parts);
    return o;
}

void embolden(Font::Outline &o, float by)
{
    // fonts do not agree on which way their lines run: the outer ones enclose more than the inner ones
    double area = 0;
    for (const std::vector<Font::Point> &line : o)
        for (size_t i = 0; i < line.size(); i++) {
            const Font::Point a = line[i], b = line[(i + 1) % line.size()];
            area += double(a.x) * double(b.y) - double(b.x) * double(a.y);
        }
    if (area > 0)
        by = -by;
    for (std::vector<Font::Point> &line : o) {
        std::vector<Font::Point> p;                 // without points that lie on each other
        for (const Font::Point q : line)
            if (p.empty() || std::hypot(q.x - p.back().x, q.y - p.back().y) > 0.01f)
                p.push_back(q);
        while (p.size() > 1 && std::hypot(p[0].x - p.back().x, p[0].y - p.back().y) <= 0.01f)
            p.pop_back();
        const size_t n = p.size();
        if (n < 3)
            continue;
        line.resize(n);
        for (size_t i = 0; i < n; i++) {
            const Font::Point a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n];
            float ax = b.x - a.x, ay = b.y - a.y, cx = c.x - b.x, cy = c.y - b.y;
            const float al = std::hypot(ax, ay), cl = std::hypot(cx, cy);
            ax /= al, ay /= al, cx /= cl, cy /= cl;
            // with the ink to the right of the line, outwards is to the left
            const float nx = -(ay + cy), ny = ax + cx, k = 2 * by / std::max(nx * nx + ny * ny, 1.0f);
            line[i] = {b.x + nx * k, b.y + ny * k};
        }
    }
}

// Every edge adds to each row how much of the pixels right of it is covered; the sum from the left is the cover
void fillOutline(Mask &to, const Font::Outline &o, float scale, float x, float y)
{
    if (to.width < 1 || to.height < 1)
        return;
    const int w = to.width, h = to.height;
    std::vector<float> sum(size_t(w + 2) * size_t(h), 0.0f);
    auto edge = [&](float x0, float y0, float x1, float y1) {
        if (y0 == y1)
            return;
        const float way = y0 < y1 ? 1.0f : -1.0f;
        if (y0 > y1)
            std::swap(x0, x1), std::swap(y0, y1);
        if (y1 <= 0 || y0 >= float(h))
            return;
        const float slope = (x1 - x0) / (y1 - y0);
        if (y0 < 0)
            x0 -= y0 * slope, y0 = 0;
        float at = x0;
        for (int row = int(y0); row < h && float(row) < y1; row++) {
            const float top = std::max(y0, float(row)), bottom = std::min(y1, float(row + 1)), dy = bottom - top;
            const float next = at + slope * dy;
            float l = std::clamp(std::min(at, next), 0.0f, float(w)), r = std::clamp(std::max(at, next), 0.0f, float(w));
            at = next;
            float *s = &sum[size_t(row) * size_t(w + 2)];
            const float d = way * dy;
            const int first = int(l), last = int(std::ceil(r));
            if (last <= first + 1) {                // within one pixel
                const float part = 1 - ((l + r) / 2 - float(first));
                s[first] += d * part, s[first + 1] += d * (1 - part);
            } else {
                const float each = 1 / (r - l), a = float(first + 1) - l, begin = 0.5f * each * a * a;
                s[first] += d * begin;
                if (last == first + 2) {
                    const float b = r - float(first + 1), end = 0.5f * each * b * b;
                    s[first + 1] += d * (1 - begin - end), s[first + 2] += d * end;
                } else {
                    s[first + 1] += d * (each * (a + 0.5f) - begin);
                    for (int k = first + 2; k < last - 1; k++)
                        s[k] += d * each;
                    const float upto = each * (a + float(last - first - 3) + 0.5f), b = r - float(last - 1), end = 0.5f * each * b * b;
                    s[last - 1] += d * (1 - upto - end), s[last] += d * end;
                }
            }
        }
    };
    for (const std::vector<Font::Point> &line : o)
        for (size_t i = 0; i < line.size(); i++) {
            const Font::Point a = line[i], b = line[(i + 1) % line.size()];
            edge(x + a.x * scale - float(to.left), y - a.y * scale - float(to.top), x + b.x * scale - float(to.left), y - b.y * scale - float(to.top));
        }
    for (int row = 0; row < h; row++) {
        float s = 0;
        for (int k = 0; k < w; k++) {
            s += sum[size_t(row) * size_t(w + 2) + size_t(k)];
            float &c = to.cover[size_t(row) * size_t(w) + size_t(k)];
            c = std::max(c, std::min(std::fabs(s), 1.0f));
        }
    }
}

void Mask::begin(int x0, int y0, int x1, int y1)
{
    left = x0, top = y0, width = std::max(0, x1 - x0), height = std::max(0, y1 - y0);
    cover.assign(size_t(width) * size_t(height), 0.0f);
}

// ---------------------------------------------------------------- writing
const Font::Drawn &Font::draw(int g, float pixels, float weight, int shift)
{
    const uint64_t name = uint64_t(g & 0xFFFF) << 48 | uint64_t(uint32_t(std::lround(pixels * 64)) & 0xFFFFFF) << 24 | uint64_t(uint32_t(std::lround(weight * 65536)) & 0x3FFFFF) << 2 | uint64_t(shift & 3);
    const auto [there, added] = drawn.try_emplace(name);
    Drawn &d = there->second;
    if (!added)
        return d;
    Outline o = outline(g);
    if (weight != 0)
        embolden(o, weight * float(units) / 2);
    const float scale = pixels / float(units), x = float(shift) / 4;
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (const auto &line : o)
        for (const Point p : line)
            x0 = std::min(x0, p.x), x1 = std::max(x1, p.x), y0 = std::min(y0, p.y), y1 = std::max(y1, p.y);
    if (x0 > x1)
        return d = {0, 0, 0, 0, {}}, d;
    Mask m;
    const float most = 4 * pixels + 8;              // no letter is larger
    auto whole = [&](float v) { return int(std::floor(std::clamp(v, -most, most))); };
    m.begin(whole(x0 * scale + x), whole(-y1 * scale), whole(x1 * scale + x) + 1, whole(-y0 * scale) + 1);
    fillOutline(m, o, scale, x, 0);
    d = {m.left, m.top, m.width, m.height, std::vector<uint8_t>(m.cover.size())};
    for (size_t i = 0; i < m.cover.size(); i++)
        d.cover[i] = uint8_t(m.cover[i] * 255 + 0.5f);
    drawnBytes += d.cover.size();
    return d;
}

float Font::length(const std::string &text, const Style &s) const
{
    if (!good())
        return 0;
    float n = 0;
    int before = -1;
    for (const int g : glyphs(text, s.apart == 0))
        n += (before >= 0 ? kern(before, g) + s.apart * float(units) : 0) + advance(g), before = g;
    return n * s.size / float(units);
}

float Font::write(Mask &to, float x, float y, const std::string &text, const Style &s)
{
    if (!good())
        return 0;
    if (drawnBytes > 6u << 20)                      // a window that is being made larger asks for every size once
        drawn.clear(), drawnBytes = 0;
    const float unit = s.size / float(units);
    const int line = int(std::lround(y));
    float at = x;
    int before = -1;
    for (const int g : glyphs(text, s.apart == 0)) {
        at += before >= 0 ? kern(before, g) * unit + s.apart * s.size : 0;
        const int quarters = int(std::lround(at * 4)), whole = quarters >> 2;
        const Drawn &d = draw(g, s.size, s.weight, quarters & 3);
        const int x0 = std::max(whole + d.x, to.left), x1 = std::min(whole + d.x + d.width, to.left + to.width), y0 = std::max(line + d.y, to.top), y1 = std::min(line + d.y + d.height, to.top + to.height);
        for (int py = y0; py < y1; py++)
            for (int px = x0; px < x1; px++) {
                float &c = to.at(px, py);
                c = std::max(c, float(d.cover[size_t(py - line - d.y) * size_t(d.width) + size_t(px - whole - d.x)]) / 255);
            }
        at += advance(g) * unit, before = g;
    }
    return at - x;
}

Mask Font::room(float x, float y, const std::string &text, const Style &s, int more) const
{
    Mask m;
    const int side = more + int(s.size * 0.4f) + 2;     // slanted letters reach out of their place
    m.begin(int(x) - side, int(y - s.size) - more - 2, int(x + length(text, s)) + side, int(y + s.size * 0.4f) + more + 2);
    return m;
}
