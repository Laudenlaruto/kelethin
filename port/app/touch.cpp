#include "touch.h"
#include "app.h"

#include <algorithm>
#include <cmath>

namespace app {
namespace {
// Places and sizes in parts of the window's height (less when it is not wide). x: from the left side, below 0 from the right one; y: from the lower side, below 0 from the upper one.
// In the middle below the game asks its questions, in the upper left is the player's health: both stay free.
struct Button { unsigned button; const char *sign; float x, y, radius; };
const Button buttons[] = {
    {CROSS, "cross", -0.25f, 0.175f, 0.066f}, {CIRCLE, "circle", -0.125f, 0.30f, 0.066f}, {SQUARE, "square", -0.375f, 0.30f, 0.066f}, {TRIANGLE, "triangle", -0.25f, 0.425f, 0.066f},
    {L1, "L1", 0.10f, 0.58f, 0.055f}, {L2, "L2", 0.10f, 0.72f, 0.055f}, {R1, "R1", -0.10f, 0.58f, 0.055f}, {R2, "R2", -0.10f, 0.72f, 0.055f},
    {SELECT, "Select", 0.10f, -0.08f, 0.055f}, {START, "Start", -0.10f, -0.08f, 0.055f}, {L3, "L3", 0.49f, 0.33f, 0.042f}, {R3, "Map", -0.53f, 0.42f, 0.042f},
    {UP, "up", 0.64f, 0.22f, 0.040f}, {DOWN, "down", 0.64f, 0.08f, 0.040f}, {LEFT, "left", 0.57f, 0.15f, 0.040f}, {RIGHT, "right", 0.71f, 0.15f, 0.040f}};
const int BUTTONS = int(std::size(buttons)), RING = 2 * BUTTONS, KNOB = RING + 1;      // the pictures: every button free and held, the ring of a stick and what is moved in it
struct Stick { float x, y, radius, zoneX, zoneY; int axis; };                         // the zone: from the corner to there, a finger takes the stick
const Stick sticks[] = {{-0.64f, 0.15f, 0.085f, 0, 0, 0}, {0.26f, 0.25f, 0.13f, 0.44f, 0.50f, 2}};
struct Touch { uint64_t finger; float x, y; int stick; float fromX, fromY; };          // stick: -1 none; from: where its middle is
std::vector<Touch> touches;
TouchRoom room;

float unit() { return std::min(float(room.height), float(room.width) / 1.75f); }
float placeX(float x) { return x < 0 ? float(room.width - room.right) + x * unit() : float(room.left) + x * unit(); }
float placeY(float y) { return y < 0 ? -y * unit() : float(room.height) - y * unit(); }

const Button *under(float x, float y)       // the nearest one, and a finger need not hit it exactly
{
    const Button *best = nullptr;
    float least = 1.35f;
    for (const Button &b : buttons)
        if (const float d = std::hypot(x - placeX(b.x), y - placeY(b.y)) / (b.radius * unit()); d < least)
            least = d, best = &b;
    return best;
}
bool taken(int stick) { return std::any_of(touches.begin(), touches.end(), [&](const Touch &t) { return t.stick == stick; }); }
// How far a finger has moved its stick, -1 to 1
void moved(const Touch &t, float &x, float &y)
{
    const float r = sticks[t.stick].radius * unit();
    x = (t.x - t.fromX) / r, y = (t.y - t.fromY) / r;
    if (const float l = std::hypot(x, y); l > 1)
        x /= l, y /= l;
}
}  // namespace

void touchRoom(const TouchRoom &r)
{
    if (!(r == room))
        touches.clear(), room = r;
}

void touchFinger(uint64_t finger, Finger what, float x, float y)
{
    const auto known = std::find_if(touches.begin(), touches.end(), [&](const Touch &t) { return t.finger == finger; });
    if (what == Finger::MOVES) {
        if (known != touches.end())
            known->x = x, known->y = y;
        return;
    }
    if (known != touches.end())
        touches.erase(known);
    if (what == Finger::UP)
        return;
    Touch t = {finger, x, y, -1, 0, 0};
    for (int k = 0; k < 2 && !under(x, y); k++) {
        const Stick &s = sticks[k];
        const float mx = placeX(s.x), my = placeY(s.y);
        const bool zone = s.zoneX > 0 && x < placeX(s.zoneX) && y > placeY(s.zoneY);
        if (taken(k) || !(zone || std::hypot(x - mx, y - my) < s.radius * 1.3f * unit()))
            continue;
        t.stick = k, t.fromX = zone ? x : mx, t.fromY = zone ? y : my;      // the left one comes to the thumb
    }
    touches.push_back(t);
}

void touchClear() { touches.clear(); }

unsigned touchHeld(float *axes)
{
    unsigned held = 0;
    for (const Touch &t : touches)
        if (t.stick >= 0)
            moved(t, axes[sticks[t.stick].axis], axes[sticks[t.stick].axis + 1]);
        else if (const Button *b = under(t.x, t.y))         // so a thumb may slide from one to the next
            held |= b->button;
    return held;
}

int touchSize() { return std::max(8, int(0.17f * unit())); }

std::vector<Canvas> touchPictures()
{
    const int size = touchSize();
    const float middle = float(size) / 2, edge = middle - 2, thin = std::max(1.5f, float(size) / 60);
    const auto round = [&](float radius) {
        Line l;
        for (int i = 0; i <= 64; i++)
            l.push_back({middle + radius * std::cos(float(i) * 0.0981748f), middle + radius * std::sin(float(i) * 0.0981748f)});
        return l;
    };
    const auto disc = [&](Canvas &c, float radius, Color color) {
        for (int y = 0; y < size; y++)
            for (int x = 0; x < size; x++)
                c.put(x, y, color, std::clamp(radius - std::hypot(float(x) + 0.5f - middle, float(y) + 0.5f - middle) + 0.5f, 0.0f, 1.0f));
    };
    const auto line = [&](Canvas &c, const Line &l, float thick, Color color) {
        Mask m;
        m.begin(0, 0, size, size), stroke(m, l, thick, thick, thick);
        c.lay(m, [&](int, int) { return color; });
    };
    std::vector<Canvas> all;
    for (const Button &b : buttons)
        for (int held = 0; held < 2; held++) {
            Canvas c;
            c.begin(size, size);
            const std::string sign = b.sign;
            const float a = held ? 1 : 0.62f, r = middle * 0.42f, thick = middle * 0.13f;
            disc(c, edge, held ? Color{0.30f, 0.24f, 0.12f, 0.72f} : Color{0.03f, 0.05f, 0.06f, 0.42f});
            line(c, round(edge - thin), thin, held ? Color{1, 0.85f, 0.55f, 1} : Color{0.85f, 0.88f, 0.84f, 0.42f});
            const auto at = [&](float x, float y) { return Font::Point{middle + x * r, middle + y * r}; };
            const Color plain = {0.93f, 0.94f, 0.90f, a};
            if (sign == "cross")
                line(c, {at(-0.8f, -0.8f), at(0.8f, 0.8f)}, thick, {0.60f, 0.72f, 0.95f, a}), line(c, {at(0.8f, -0.8f), at(-0.8f, 0.8f)}, thick, {0.60f, 0.72f, 0.95f, a});
            else if (sign == "circle")
                line(c, round(r * 0.95f), thick, {0.95f, 0.45f, 0.42f, a});
            else if (sign == "square")
                line(c, {at(-0.8f, -0.8f), at(0.8f, -0.8f), at(0.8f, 0.8f), at(-0.8f, 0.8f), at(-0.8f, -0.8f)}, thick, {0.90f, 0.58f, 0.82f, a});
            else if (sign == "triangle")
                line(c, {at(0, -1), at(0.95f, 0.65f), at(-0.95f, 0.65f), at(0, -1)}, thick, {0.45f, 0.85f, 0.68f, a});
            else if (b.button & (UP | DOWN | LEFT | RIGHT)) {
                const float s = b.button & (DOWN | RIGHT) ? 1 : -1;
                b.button & (UP | DOWN) ? line(c, {at(-0.9f, -0.45f * s), at(0, 0.45f * s), at(0.9f, -0.45f * s)}, thick * 1.2f, plain)
                                       : line(c, {at(-0.45f * s, -0.9f), at(0.45f * s, 0), at(-0.45f * s, 0.9f)}, thick * 1.2f, plain);
            } else {
                Font &f = face(Face::TEXT);
                Font::Style s = {middle * 0.85f, 0, 0.02f};
                s.size *= std::min(1.0f, edge * 1.5f / f.length(sign, s));
                const float x = middle - f.length(sign, s) / 2, y = middle + s.size * 0.33f;
                Mask m = f.room(x, y, sign, s, 2);
                f.write(m, x, y, sign, s);
                c.lay(m, [&](int, int) { return plain; });
            }
            all.push_back(c);
        }
    Canvas ring, knob;
    ring.begin(size, size), disc(ring, edge, {0.03f, 0.05f, 0.06f, 0.28f}), line(ring, round(edge - thin), thin, {0.85f, 0.88f, 0.84f, 0.42f});
    knob.begin(size, size), disc(knob, edge, {0.80f, 0.82f, 0.76f, 0.38f}), line(knob, round(edge - thin), thin, {1, 0.95f, 0.8f, 0.6f});
    all.push_back(ring), all.push_back(knob);
    return all;
}

std::vector<TouchSprite> touchSprites()
{
    std::vector<TouchSprite> all;
    float axes[4];
    const unsigned held = touchHeld(axes);
    for (int k = 0; k < 2; k++) {
        float x = placeX(sticks[k].x), y = placeY(sticks[k].y), mx = 0, my = 0;
        const float r = sticks[k].radius * unit();
        for (const Touch &t : touches)
            if (t.stick == k)
                x = t.fromX, y = t.fromY, moved(t, mx, my);
        all.push_back({RING, x, y, 2 * r}), all.push_back({KNOB, x + mx * r, y + my * r, r});
    }
    for (int k = 0; k < BUTTONS; k++)
        all.push_back({2 * k + (held & buttons[k].button ? 1 : 0), placeX(buttons[k].x), placeY(buttons[k].y), 2 * buttons[k].radius * unit()});
    return all;
}
}  // namespace app
