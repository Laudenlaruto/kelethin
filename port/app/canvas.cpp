#include "canvas.h"

#include <array>
#include <cmath>
#include <utility>

namespace {
// A function of something between 0 and 1, looked up
template <class F> std::array<float, 1025> tableOf(F f)
{
    std::array<float, 1025> t;
    for (size_t i = 0; i < t.size(); i++)
        t[i] = f(float(i) / 1024);
    return t;
}
float look(const std::array<float, 1025> &t, float x) { return t[size_t(std::clamp(x, 0.0f, 1.0f) * 1024 + 0.5f)]; }

float show(float v) { v *= 0.82f; return std::pow(std::clamp(v * (2.51f * v + 0.03f) / (v * (2.43f * v + 0.59f) + 0.14f), 0.0f, 1.0f), 1 / 2.2f); }
float number(int x, int y, int seed)
{
    unsigned h = unsigned(x) * 374761393u + unsigned(y) * 668265263u + unsigned(seed) * 2246822519u;
    h = (h ^ h >> 13) * 1274126177u;
    return float((h ^ h >> 16) & 0xFFFFFF) / 16777216.0f;
}
float noise(float x, float y, int seed)
{
    const int i = int(std::floor(x)), j = int(std::floor(y));
    float u = x - float(i), v = y - float(j);
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    return (number(i, j, seed) * (1 - u) + number(i + 1, j, seed) * u) * (1 - v) + (number(i, j + 1, seed) * (1 - u) + number(i + 1, j + 1, seed) * u) * v;
}
float toSegment(float x, float y, Font::Point a, Font::Point b)
{
    const float dx = b.x - a.x, dy = b.y - a.y, n = dx * dx + dy * dy;
    const float t = n > 0 ? std::clamp(((x - a.x) * dx + (y - a.y) * dy) / n, 0.0f, 1.0f) : 0;
    return std::hypot(x - a.x - t * dx, y - a.y - t * dy);
}

// One box after the other, three times: nearly a bell
void boxes(std::vector<float> &p, int w, int h, int r)
{
    std::vector<float> line(size_t(std::max(w, h))), sum(size_t(w), 0.0f), other(p.size());
    const float each = 1 / float(2 * r + 1);
    for (int n = 0; n < 3; n++) {
        for (int y = 0; y < h; y++) {
            const float *s = &p[size_t(y) * size_t(w)];
            float *d = &other[size_t(y) * size_t(w)], a = 0;
            for (int x = 0; x < std::min(r, w); x++)
                a += s[x];
            for (int x = 0; x < w; x++) {
                a += x + r < w ? s[x + r] : 0;
                d[x] = a * each;
                a -= x >= r ? s[x - r] : 0;
            }
        }
        // the same downwards, row by row, because the memory lies that way
        std::fill(sum.begin(), sum.end(), 0.0f);
        auto row = [&](int y) { return &other[size_t(y) * size_t(w)]; };
        for (int y = 0; y < std::min(r, h); y++)
            for (int x = 0; x < w; x++)
                sum[size_t(x)] += row(y)[x];
        for (int y = 0; y < h; y++) {
            float *d = &p[size_t(y) * size_t(w)];
            if (y + r < h)
                for (int x = 0; x < w; x++)
                    sum[size_t(x)] += row(y + r)[x];
            for (int x = 0; x < w; x++)
                d[x] = std::max(0.0f, sum[size_t(x)] * each);
            if (y >= r)
                for (int x = 0; x < w; x++)
                    sum[size_t(x)] -= row(y - r)[x];
        }
    }
}
}  // namespace

Light light(unsigned hex)
{
    auto part = [](unsigned v) { return std::pow(float(v & 255) / 255, 2.2f); };
    return {part(hex >> 16), part(hex >> 8), part(hex)};
}
Color shown(Light c, float a) { return {show(c.r), show(c.g), show(c.b), a}; }

float cloudy(float x, float y, int seed)
{
    float k = 0.5f, t = 0;
    for (int i = 3; i >= 0; i--, k *= 0.5f, x = x * 2.03f + 7.1f, y = y * 2.03f + 3.7f)
        t += k * noise(x, y, seed + i);
    return t;
}

float Canvas::stronger(float c)
{
    static const std::array<float, 1025> t = tableOf([](float x) { return std::pow(x, 0.75f); });
    return look(t, c);
}

void Canvas::begin(int w, int h)
{
    left = top = 0, width = std::max(w, 1), height = std::max(h, 1);
    pixels.assign(size_t(width) * size_t(height) * 4, 0);
}
void Canvas::begin(const Mask &m)
{
    left = m.left, top = m.top, width = m.width, height = m.height;
    pixels.assign(size_t(width) * size_t(height) * 4, 0);
}

void Canvas::shade(const Mask &m, float strength)
{
    static const std::array<float, 1025> t = tableOf([](float x) { return 1 - std::pow(1 - x, 1 / 2.2f); });        // half the light is not half as bright
    for (int y = std::max(m.top, top); y < std::min(m.top + m.height, top + height); y++)
        for (int x = std::max(m.left, left); x < std::min(m.left + m.width, left + width); x++)
            if (const float a = m.at(x, y) * strength; a > 0.004f)
                put(x, y, {0, 0, 0}, look(t, std::min(a, 0.97f)));
}
void Canvas::glow(const Mask &m, Light c, float strength)
{
    // What it makes of something nearly dark, as a color and how much of it lies over that
    std::array<Color, 513> steps;
    const float dark = 0.02f, was = show(dark);
    for (size_t i = 0; i < steps.size(); i++) {
        const Light sum = c * (strength * float(i) / 512) + Light{dark, dark, dark};
        const float r = show(sum.r) - was, g = show(sum.g) - was, b = show(sum.b) - was, a = std::max({r, g, b, 1e-4f}) / (1 - was);
        steps[i] = {std::min(was + r / a, 1.0f), std::min(was + g / a, 1.0f), std::min(was + b / a, 1.0f), a};
    }
    for (int y = std::max(m.top, top); y < std::min(m.top + m.height, top + height); y++)
        for (int x = std::max(m.left, left); x < std::min(m.left + m.width, left + width); x++)
            if (const float v = m.at(x, y); v > 0.002f)
                put(x, y, steps[size_t(std::min(v, 1.0f) * 512 + 0.5f)], 1);
}

void Canvas::place(const Canvas &p, int dx, int dy)
{
    const int x0 = std::max(left, p.left + dx), x1 = std::min(left + width, p.left + dx + p.width), y0 = std::max(top, p.top + dy), y1 = std::min(top + height, p.top + dy + p.height);
    for (int y = y0; y < y1; y++) {
        const uint8_t *s = &p.pixels[(size_t(y - dy - p.top) * size_t(p.width) + size_t(x0 - dx - p.left)) * 4];
        for (int x = x0; x < x1; x++, s += 4) {
            if (!s[3])
                continue;
            uint8_t *d = &pixels[(size_t(y - top) * size_t(width) + size_t(x - left)) * 4];
            if (!d[3] || s[3] == 255)
                d[0] = s[0], d[1] = s[1], d[2] = s[2], d[3] = s[3];
            else
                put(x, y, {float(s[0]) / 255, float(s[1]) / 255, float(s[2]) / 255}, float(s[3]) / 255);
        }
    }
}

Mask mixed(Mask a, float much, const Mask &b, float more)
{
    for (size_t i = 0; i < std::min(a.cover.size(), b.cover.size()); i++)
        a.cover[i] = std::min(1.0f, a.cover[i] * much + b.cover[i] * more);
    return a;
}
Mask soft(const Mask &m, float radius)
{
    // a wide one is the same in a smaller picture
    const int part = radius >= 32 ? 8 : radius >= 12 ? 4 : radius >= 4 ? 2 : 1, r = std::max(1, int(std::lround(radius / float(part))));
    Mask out = m;
    if (m.cover.empty())
        return out;
    if (part == 1)
        return boxes(out.cover, m.width, m.height, r), out;
    const int w = (m.width + part - 1) / part, h = (m.height + part - 1) / part;
    std::vector<float> small(size_t(w) * size_t(h), 0.0f);
    for (int y = 0; y < m.height; y++)
        for (int k = 0; k < w; k++) {
            const float *from = &m.cover[size_t(y) * size_t(m.width)];
            float sum = 0;
            for (int x = k * part; x < std::min(k * part + part, m.width); x++)
                sum += from[x];
            small[size_t(y / part) * size_t(w) + size_t(k)] += sum;
        }
    for (float &v : small)
        v /= float(part * part);
    boxes(small, w, h, r);
    // and large again: first between two rows, then between the numbers in that
    std::vector<float> row(size_t(w) + 1);
    std::vector<std::pair<int, float>> places;
    for (int x = 0; x < m.width; x++) {
        const float u = std::clamp((float(x) + 0.5f) / float(part) - 0.5f, 0.0f, float(w - 1));
        places.push_back({int(u), u - float(int(u))});
    }
    for (int y = 0; y < m.height; y++) {
        const float v = std::clamp((float(y) + 0.5f) / float(part) - 0.5f, 0.0f, float(h - 1)), t = v - float(int(v));
        const float *a = &small[size_t(v) * size_t(w)], *b = &small[size_t(std::min(int(v) + 1, h - 1)) * size_t(w)];
        for (int x = 0; x < w; x++)
            row[size_t(x)] = a[x] * (1 - t) + b[x] * t;
        row[size_t(w)] = row[size_t(w) - 1];
        float *d = &out.cover[size_t(y) * size_t(m.width)];
        for (const auto &[i, c] : places)
            *d++ = row[size_t(i)] * (1 - c) + row[size_t(i) + 1] * c;
    }
    return out;
}

// ---------------------------------------------------------------- vines
Line curve(const Line &c)
{
    Line o;
    for (size_t k = 0; k + 3 < c.size(); k += 3)
        for (int i = k ? 1 : 0; i <= 40; i++) {
            const float t = float(i) / 40, u = 1 - t, a = u * u * u, b = 3 * u * u * t, d = 3 * u * t * t, e = t * t * t;
            o.push_back({a * c[k].x + b * c[k + 1].x + d * c[k + 2].x + e * c[k + 3].x, a * c[k].y + b * c[k + 1].y + d * c[k + 2].y + e * c[k + 3].y});
        }
    return o;
}
Line spiral(float x, float y, float radius, float from, float turns)
{
    Line o;
    for (int i = 0; i <= 70; i++) {
        const float t = float(i) / 70, a = from + turns * 6.2832f * t, q = radius * std::pow(1 - t * 0.93f, 0.9f);
        o.push_back({x + q * std::cos(a), y + q * std::sin(a)});
    }
    return o;
}

// What is thinner than a pixel covers only a part of it
void stroke(Mask &m, const Line &p, float begin, float middle, float end)
{
    for (size_t i = 0; i + 1 < p.size(); i++) {
        const float t = float(i) / (float(p.size()) - 2 + 0.0001f), swell = std::sin(t * 3.14159f), thick = t < 0.5f ? begin + (middle - begin) * swell : end + (middle - end) * swell;
        const float w = std::max(thick, 1.0f), strength = std::min(thick, 1.0f);
        const Font::Point a = p[i], b = p[i + 1];
        for (int y = std::max(m.top, int(std::min(a.y, b.y) - w) - 2); y < std::min(m.top + m.height, int(std::max(a.y, b.y) + w) + 3); y++)
            for (int x = std::max(m.left, int(std::min(a.x, b.x) - w) - 2); x < std::min(m.left + m.width, int(std::max(a.x, b.x) + w) + 3); x++) {
                float &c = m.at(x, y);
                c = std::max(c, strength * std::clamp(w * 0.5f - toSegment(float(x) + 0.5f, float(y) + 0.5f, a, b) + 0.5f, 0.0f, 1.0f));
            }
    }
}

void leaf(Mask &m, float x, float y, float length, float angle)
{
    const float ca = std::cos(angle), sa = std::sin(angle);
    for (int py = std::max(m.top, int(y - length) - 2); py < std::min(m.top + m.height, int(y + length) + 3); py++)
        for (int px = std::max(m.left, int(x - length) - 2); px < std::min(m.left + m.width, int(x + length) + 3); px++) {
            const float dx = float(px) + 0.5f - x, dy = float(py) + 0.5f - y, u = (dx * ca + dy * sa) / length, v = (-dx * sa + dy * ca) / length;
            if (u < 0 || u > 1)
                continue;
            const float half = 0.15f * std::pow(std::sin(3.14159f * std::pow(u, 0.72f)), 1.15f);
            float &c = m.at(px, py);
            c = std::max(c, std::clamp((half - std::fabs(v)) * length + 0.5f, 0.0f, 1.0f));
        }
}
