// The small display of how fast everything goes (F3): a line changes twice a second, from what was measured since the last time.
#include "app.h"
#include "canvas.h"
#include "settings.h"

#include <cmath>

namespace app {
static double since = 0, last = 0, longest = 0, waited = 0, slept = 0;
static int shownCount = 0, late = 0, gameCount = 0;
static bool there = false;

void meterSlept(double time) { slept += time; }

void meterShown(int each)                   // each: how many pictures are to be shown for one of the game's
{
    const double now = seconds(), took = now - last;
    last = now, shownCount++;
    if (took < 1)                           // not the first one, or after a pause
        longest = std::max(longest, took), late += took > 1.5 / 59.94 / each;
}

void meterTurn(int width, int height, double waits)
{
    const double now = seconds();
    gameCount++, waited += waits;
    if (!chosenSettings.meter) {
        if (there)
            gpu->corner({}, 0, 0);
        there = false, since = 0;
        return;
    }
    if (since && now < since + 0.5)
        return;
    if (since && gameCount) {
        const double time = now - since;
        char lines[4][96];
        snprintf(lines[0], sizeof lines[0], "%.0f fps, longest %.0f ms", shownCount / time, longest * 1000);
        snprintf(lines[1], sizeof lines[1], "%d late, game speed %.0f %%", late, std::min(100.0, gameCount / time / 59.94 * 100));
        snprintf(lines[2], sizeof lines[2], "Processor %.1f ms, waits for graphics %.1f ms", std::max(0.0, time - slept - waited) * 1000 / gameCount, waited * 1000 / gameCount);
        snprintf(lines[3], sizeof lines[3], "%d x %d, %ld draws, %ld triangles", gpu->width(), gpu->height(), gpu->counts.draws, gpu->counts.triangles);
        const float size = std::max(13.0f, float(std::min(height, width)) / 54), step = size * 1.35f;
        const Font::Style style = {size};
        Font &font = face(Face::TEXT);
        float wide = 0;
        for (const char *l : lines)
            wide = std::max(wide, font.length(l, style));
        Canvas c;
        c.begin(int(wide + 2 * size), int(4 * step + size));
        for (int y = 0; y < c.height; y++)
            for (int x = 0; x < c.width; x++)
                c.put(x, y, {0, 0, 0, 0.6f}, 1);
        for (int i = 0; i < 4; i++) {
            const Color color = i == 1 && late ? Color{1, 0.75f, 0.3f} : Color{0.95f, 0.95f, 0.9f};
            Mask m = font.room(size, size * 1.3f + step * float(i), lines[i], style, 2);
            font.write(m, size, size * 1.3f + step * float(i), lines[i], style);
            c.lay(m, [&](int, int) { return color; });
        }
        gpu->corner(c.pixels, c.width, c.height);
        there = true;
    }
    since = now, longest = slept = waited = 0, shownCount = late = gameCount = 0;
}
}  // namespace app
