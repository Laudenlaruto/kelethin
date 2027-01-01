// The buttons on a touch screen, without a screen: clang++ -std=c++20 -O1 -fsanitize=address,undefined $(pkg-config --cflags sdl3) port/app/test/touch.cpp port/app/touch.cpp port/app/canvas.cpp port/app/letters.cpp -I. -o build/touch_test && build/touch_test
#include "../app.h"
#include "../touch.h"

#include <cmath>
#include <map>

using namespace app;
static int wrong = 0;
#define CHECK(x) ((x) ? void() : void((wrong++, printf("line %d: %s\n", __LINE__, #x))))

static unsigned held(float &x, float &y)
{
    float a[4] = {};
    const unsigned b = touchHeld(a);
    return x = a[2], y = a[3], b;
}

int main()
{
    float x, y;
    const unsigned all[] = {CROSS, CIRCLE, SQUARE, TRIANGLE, L1, L2, R1, R2, SELECT, START, L3, R3, UP, DOWN, LEFT, RIGHT};         // in the order of the pictures
    for (const TouchRoom &r : {TouchRoom{2400, 1080}, TouchRoom{2400, 1080, 120, 90}, TouchRoom{1920, 1080}, TouchRoom{1600, 1200}, TouchRoom{1280, 720}}) {
        touchRoom(r), touchClear();
        const std::vector<TouchSprite> s = touchSprites();
        CHECK(s.size() == 4 + std::size(all));
        for (size_t i = 0; i < s.size(); i++) {
            CHECK(s[i].x - s[i].size / 2 >= float(r.left) && s[i].x + s[i].size / 2 <= float(r.width - r.right) && s[i].y - s[i].size / 2 >= 0 && s[i].y + s[i].size / 2 <= float(r.height));
            for (size_t k = 0; k < i; k++)                  // none over another (the knob of a stick is in its ring)
                CHECK((i < 4 && k / 2 == i / 2) || std::hypot(s[i].x - s[k].x, s[i].y - s[k].y) > (s[i].size + s[k].size) / 2);
        }
        for (size_t i = 0; i < std::size(all); i++) {       // every button, and that it lights up
            touchFinger(1, Finger::DOWN, s[4 + i].x, s[4 + i].y);
            CHECK(held(x, y) == all[i] && x == 0 && y == 0 && touchSprites()[4 + i].picture == int(2 * i + 1));
            touchFinger(1, Finger::UP, 0, 0);
            CHECK(!held(x, y));
        }
        // two fingers at once, and one that slides to the next button
        touchFinger(1, Finger::DOWN, s[4 + 8].x, s[4 + 8].y), touchFinger(2, Finger::DOWN, s[4 + 3].x, s[4 + 3].y);
        CHECK(held(x, y) == (SELECT | TRIANGLE));
        touchFinger(2, Finger::MOVES, s[4 + 2].x, s[4 + 2].y);
        CHECK(held(x, y) == (SELECT | SQUARE));
        touchClear(), CHECK(!held(x, y));
        // the left stick begins under the thumb, goes to its edge and no further, and presses nothing on the way
        touchFinger(1, Finger::DOWN, s[2].x - 20, s[2].y + 10), CHECK(!held(x, y) && x == 0 && y == 0);
        touchFinger(2, Finger::DOWN, s[4].x, s[4].y);
        touchFinger(1, Finger::MOVES, s[2].x - 20 + s[2].size / 4, s[2].y + 10), CHECK(held(x, y) == CROSS && std::fabs(x - 0.5f) < 0.01f && y == 0);
        touchFinger(1, Finger::MOVES, s[2].x, s[2].y - 5000), CHECK(held(x, y) == CROSS && std::fabs(y + 1) < 0.01f);
        touchFinger(1, Finger::UP, 0, 0), CHECK(held(x, y) == CROSS && y == 0);
        touchFinger(9, Finger::MOVES, s[4].x, s[4].y), touchClear();
        float a[4] = {};
        touchFinger(3, Finger::DOWN, s[0].x, s[0].y), touchFinger(3, Finger::MOVES, s[0].x + s[0].size, s[0].y), CHECK(touchHeld(a) == 0 && a[0] == 1 && a[2] == 0);
        const auto p = touchPictures();
        CHECK(p.size() == 2 * std::size(all) + 2);
        for (const Canvas &c : p)
            CHECK(c.width == touchSize() && c.height == touchSize());
    }
    printf(wrong ? "%d WRONG\n" : "all right\n", wrong);
    return wrong != 0;
}
