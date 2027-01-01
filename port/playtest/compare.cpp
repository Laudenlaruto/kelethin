#include "compare.h"
#include "playtest.h"
#include "../reference/start.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

static std::string creatureLine(const CreatureSeen &c)
{
    char t[400];
    uint32_t w[2];
    memcpy(w, &c.hitPoints, 8);
    int n = snprintf(t, sizeof t, " hp %08x damage %08x state %d timer %d", w[0], w[1], c.state, c.stateTimer);
    for (int i = 0; i < c.slots && i < 8; i++) {
        memcpy(w, &c.position[i], 4), memcpy(w + 1, &c.weight[i], 4);
        n += snprintf(t + n, sizeof t - size_t(n), " [%08x %08x]", w[0], w[1]);
    }
    return t;
}

int Comparison::seedOf(const void *object) const
{
    auto a = address.find(object);
    if (a == address.end() && getenv("SEEDS"))
        printf("seed of something unknown: %p\n", object);
    return a == address.end() ? 0 : int(a->second);
}

static Comparison *current;                     // for visitObjects(), which takes a plain function

int Comparison::differences(unsigned frame)
{
    EE &ee = ps2.ee;
    auto word = [&](const char *n) -> uint32_t & { return ee.at<uint32_t>(ps2.need(n)); };
    current = this;
    here.clear(), objects.clear(), kinds.clear();
    visitObjects([](const ObjectSeen *o) {
        std::string s = objectLine(o->type, o->name ? o->name : "-", o->pos, o->radius, o->height, o->flags, o->heading, o->seed, o->c28, o->c29);
        CreatureSeen c;
        if (seeCreature(o->object, &c))
            s += creatureLine(c);
        for (char **t = o->tags; t && *t; t++)
            s += std::string(" |") + *t;
        current->here.push_back(s);
        current->objects.push_back(o->object);
        current->kinds.push_back(o->type);
    });
    std::vector<std::string> there;
    const std::vector<uint32_t> places = ps2.objects();
    address.clear();
    for (size_t k = 0; k < std::min(objects.size(), places.size()); k++)
        address[objects[k]] = places[k];
    creatures = 0;
    for (uint32_t o : places) {
        std::string s = ps2.line(o);
        if (ee.at<int>(o + 0xC) & 0x20) {
            CreatureSeen c;
            c.hitPoints = ee.at<float>(o + 0x230), c.damageTaken = ee.at<float>(o + 0xC0), c.state = ee.at<short>(o + 0x23C), c.stateTimer = ee.at<short>(o + 0x31A), c.slots = ee.at<char>(o + 0x124);
            for (int i = 0; i < c.slots && i < 8; i++)
                c.position[i] = ee.at<float>(o + 0x128 + 0x20 * uint32_t(i) + 0x18), c.weight[i] = ee.at<float>(o + 0x128 + 0x20 * uint32_t(i) + 8);
            s.insert(std::min(s.find(" |"), s.size()), creatureLine(c));
            creatures++;
            auto old = health.find(o);
            if (old != health.end() && c.hitPoints < old->second) {
                (ee.at<int>(o + 0xC) & 0x40 ? playerHits : hits)++;
                deaths += c.hitPoints <= 0 && old->second > 0;
            }
            health[o] = c.hitPoints;
        }
        there.push_back(s);
    }
    if (getenv("MISTAKE") && unsigned(atoi(getenv("MISTAKE"))) == frame && !here.empty())
        here[here.size() / 2].back() ^= 1;
    made += frame && there.size() > before ? int(there.size() - before) : 0;
    before = there.size();
    int different = 0;
    auto differ = [&](const std::string &what) {
        if (different++ < (getenv("ALL") ? 1000 : 3))
            printf("  %s frame %u: %s\n", level, frame, what.c_str());
    };
    for (size_t k = 0; k < std::max(here.size(), there.size()); k++) {
        std::string x = k < here.size() ? here[k] : "nothing", y = k < there.size() ? there[k] : "nothing";
        if (x != y)
            differ("object " + std::to_string(k) + "\n    here    " + x.substr(0, 420) + "\n    the PS2 " + y.substr(0, 420));
        else if (k < places.size())             // the same at first sight: then everything in it
            if (!fields.compare(kinds[k], objects[k], ee, places[k], [&](const std::string &m) { differ("object " + std::to_string(k) + ", " + here[k].substr(0, here[k].find(" at ")) + ", " + m); }))
                unknown[kinds[k]]++;
    }
    int size = 0;
    const unsigned char *record = playerRecord(&size);
    for (int k = 0; k + 4 <= size; k += 4) {
        uint32_t x, y = ee.at<uint32_t>(ps2.need("player") + uint32_t(k));
        memcpy(&x, record + k, 4);
        // Items (3 pages of 64, 0x48 bytes each): of a free attribute only the type -1 is set, and of the others nothing says how many of the three values are in use; the rest is
        // what happened to lie on the stack.
        if (const int in = (k - 0x148) % 0x1208 % 0x48; k >= 0x148 && k < 0x148 + 3 * 0x1208 && (k - 0x148) % 0x1208 < 0x1200 && (in == 4 || in == 0x20) && (x & 0xFFFF) == (y & 0xFFFF))
            continue;                       // the gaps behind the quantity and behind prefix and suffix
        if (const int page = (k - 0x148) / 0x1208, in = (k - 0x148) % 0x1208 % 0x48; k >= 0x148 && page < 3 && (k - 0x148) % 0x1208 < 0x1200 && in >= 0x24) {
            if ((in - 0x24) % 8 == 4 || in == 0x44)                 // 0x44: nobody uses it
                continue;
            if ((x & 0xFFFF) == 0xFFFF && (y & 0xFFFF) == 0xFFFF)
                continue;
        }
        if (x == y || (x && y >= 0x100000 && y < 0x2000000 && !(y & 3) && x >= 0x100000))       // two addresses
            continue;
        char t[80];
        snprintf(t, sizeof t, "player+%#x: %08x, the PS2 %08x", k, x, y);
        differ(t);
    }
    unsigned a, b;
    randomStates(&a, &b);
    if (a != word("eRandState") || b != word("syncRandState")) {
        char t[120];
        snprintf(t, sizeof t, "random numbers %08x %08x, the PS2 %08x %08x", a, b, word("eRandState"), word("syncRandState"));
        differ(t);
    }
    return different;
}
