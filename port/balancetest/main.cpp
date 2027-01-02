// What the setting "Balance" does, in the game's own code. run.sh starts it once for each check, because what many spells leave behind fills the memory.
//   balancetest IMAGE RACE               health and mana; RACE 0 to 9, two for each class
//   balancetest IMAGE RACE SKILL         what a skill does, by the original and by the improved balance
//   balancetest IMAGE RACE Orc 62 3 50   the skeleton against an orc: difficulty of the level, mode (1 to 3), level of the character
#include "../data/data.h"
#include "../data/functions.h"
#include "../platform/disc.h"
#include "../platform/host.h"
#include "../platform/platform.h"
#include "../playtest/playtest.h"
#include "balance.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IOLBF, 0);
    if (argc < 3 || !disc::open(argv[1]))
        return printf("see port/balancetest/main.cpp\n"), 1;
    data::function = gameFunction;
    if (!data::load(disc::whole("SLUS_205.65")))
        return printf("%s\n", data::problems[0].c_str()), 1;
    PS2Numbers numbers;
    newGame(getenv("LEVEL") ? getenv("LEVEL") : "faydark1_f0", atoi(argv[2]), 1234);
    const int c = balanceClass();
    bool good = true;
    if (argc > 6) {
        for (int b = 0; b < 2; b++) {
            host_balance = b;
            balanceHero(atoi(argv[6]), (atoi(argv[6]) - 1) * 3 / 2);
            Duel d = {}, last = {};
            int won = 0, n = 0;
            float seconds = 0;
            for (unsigned r = 1; r <= 9; r++)
                if (balanceDuel(argv[3], 20, float(atof(argv[4])), atoi(argv[5]), r * 7919, &d))
                    n++, won += d.won, seconds += d.seconds, last = d;
            printf("%-8s difficulty %2s mode %s level %2s %s: skeleton %3d, health %4.0f, blow %3.0f-%3.0f | enemy health %4.0f, blow %3.0f-%3.0f | won %d of %d, %4.1f s\n", argv[3], argv[4], argv[5], argv[6], b ? "improved" : "original",
                   last.power, double(last.health), double(last.least), double(last.most), double(last.enemyHealth), double(last.enemyLeast), double(last.enemyMost), won, n, double(seconds / float(n)));
        }
        return 0;
    }
    if (argc < 4) {
        static const float health[5] = {2.4f, 2, 2.1f, 2, 1.6f}, mana[5] = {1.5f, 2.2f, 2.2f, 1.7f, 2.4f};     // a point, as in Return to Arms
        for (int points : {0, 74}) {
            float h[2], m[2];
            for (int b = 0; b < 2; b++)
                host_balance = b, balanceHero(50, points), balanceVitals(&h[b], &m[b]);
            const bool right = std::fabs(h[1] - h[0] - float(points) * (health[c] - 0.5f)) < 1.5f && std::fabs(m[1] - m[0] - float(points) * (mana[c] - 0.5f)) < 1.5f;
            printf("class %d, %2d points: health %.0f -> %.0f, mana %.0f -> %.0f%s\n", c, points, double(h[0]), double(h[1]), double(m[0]), double(m[1]), right ? "  all right" : "  WRONG"), good &= right;
        }
        return !good;
    }
    const int skill = atoi(argv[3]);
    float d[2] = {};
    const bool weapon = skill >= 12 && skill <= 14;
    std::vector<float> each[2];
    for (unsigned r = 1; r <= (weapon ? 1 : 8); r++)
        for (int b = 0; b < 2; b++) {
            host_balance = b, balanceHero(50, 74);      // 74 points of intelligence: 74 % more
            const float one = weapon ? float(balanceWeapon(skill, 20)) : balanceSpell("Orc", skill, 20, r * 7919, r % 2 ? 20 : 70);
            good &= one >= 0;                           // below: there was no room for a target
            if (one > 0)
                each[b].push_back(one);
        }
    for (int b = 0; b < 2; b++)                         // the one in the middle: now and then a spell hits twice, or not at all
        if (std::sort(each[b].begin(), each[b].end()); !each[b].empty())
            d[b] = each[b][each[b].size() / 2];
    const float times = d[0] > 0 ? d[1] / d[0] : 0;
    const bool strength = skill == 49 || skill == 35 || skill == 41 || skill == 38 || skill == 46, arrow = skill >= 43 && skill <= 45;
    good &= strength ? times > 0.8f && times < 1.2f : times > (arrow ? 1.2f : 1.5f) && times < 2;       // an arrow's own damage and the fire it lights stay as they are
    printf("class %d, skill %2d: %5.0f -> %5.0f  x %.2f%s\n", c, skill, double(d[0]), double(d[1]), double(times), good ? "  all right" : "  WRONG");
    if (skill == 23 || skill == 37) {                   // they do not say who cast them, and a skeleton did not feel them
        host_balance = 0;
        const float before = balanceSpell("Skeleton", skill, 20, 7919, 70);
        host_balance = 1;
        const float after = balanceSpell("Skeleton", skill, 20, 7919, 70);
        printf("class %d, skill %2d on a skeleton: %.0f -> %.0f%s\n", c, skill, double(before), double(after), before == 0 && after > 0 ? "  all right" : "  WRONG"), good &= before == 0 && after > 0;
    }
    return !good;
}
