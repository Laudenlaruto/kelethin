// The texts that the game puts together (usprintf), here and by the PS2's own instructions (port/ee). There every argument is a float, the address of a word, too; here such a float carries a
// number that stands for the address (TEXT_ARGUMENT in src/ptrint.h).
//   texttest <image>        SHOW=1 prints all texts, MISTAKE=1 spoils one, to see that the test notices
#include "texttest.h"
#include "../data/data.h"
#include "../data/functions.h"
#include "../platform/disc.h"
#include "../platform/platform.h"
#include "../reference/original.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>
#include <vector>

static std::string plain(const unsigned short *t)
{
    std::string s;
    for (; *t && s.size() < 2000; t++)
        s += *t >= 32 && *t < 127 ? std::string(1, char(*t)) : "{" + std::to_string(*t) + "}";
    return s;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IOLBF, 0);
    if (argc < 2 || !disc::open(argv[1]))
        return printf("%s\n", argc < 2 ? "texttest <image>" : disc::problem.c_str()), 1;
    data::function = gameFunction;
    if (!data::load(disc::whole("SLUS_205.65")))
        return printf("%s\n", data::problems[0].c_str()), 1;
    {
        PS2Numbers numbers;
        startGame();
    }
    Original ps2(getenv("ELF") ? getenv("ELF") : "build/port/program.elf");
    EE &ee = ps2.ee;
    ps2.start();
    if (ee.error)
        return printf("the reference stopped at the start: %s\n", ee.error), 1;

    static unsigned short out[0x1000];
    const uint32_t OUT = 0x3E40000, WIDE = 0x3E42000;      // free memory there
    int compared = 0, wrong = 0;
    const bool show = getenv("SHOW"), mistake = getenv("MISTAKE");
    auto same = [&](const std::string &what) {
        const std::string here = plain(out), there = ee.error ? std::string("stopped: ") + ee.error : plain(&ee.at<unsigned short>(OUT));
        const bool differs = here != there;
        compared++, wrong += differs;
        if (differs || show)
            printf("%s %s\n  here: %s\n", differs ? "DIFFERENT" : "the same", what.c_str(), here.c_str());
        if (differs)
            printf("  PS2:  %s\n", there.c_str());
        ee.error = nullptr;
    };
    auto clear = [&] { memset(out, 0, sizeof out), memset(&ee.at<char>(OUT), 0, sizeof out); };

    // every text of the disc with a word in it
    static const unsigned short wide[] = {'w', 'i', 'd', 'e', 0};
    memcpy(&ee.at<char>(WIDE), wide, sizeof wide);
    for (int i = 0; i < 0x2000; i++) {
        const char *name = nameOfText(i);
        const std::string t = name ? plain(textOf(name)) : "";
        if (t.find("%s") == std::string::npos && t.find("%u") == std::string::npos)
            continue;
        clear();
        {
            PS2Numbers numbers;
            together(out, name, 3 + mistake, "word", wide);
        }
        std::vector<float> a;
        for (size_t k = 0; k + 1 < t.size() && a.size() < 8; k++)
            if (t[k] == '%')
                switch (t[++k]) {
                case 'd': case 'f': a.push_back(float(3 + a.size())); break;
                case 'c': a.push_back('A'); break;
                case 's': a.push_back(float(ps2.text("word", 1))); break;
                case 'u': a.push_back(float(WIDE)); break;
                }
        a.resize(8);
        ps2.call("textGetString__FPc", {ps2.text(name)});
        ps2.call("usprintf__FPUsT0ffffffff", {OUT, ee.r[2].lo}, a);
        same(std::string("text ") + name);
    }
    // what the game itself says about its skills
    for (int skill = 0; skill < 63; skill++)
        for (int rank = 1; rank <= 20; rank++) {
            clear();
            const char *type;
            {
                PS2Numbers numbers;
                type = skillText(out, skill, rank);
            }
            const std::string function = std::string("getRankDescription__") + (type ? type : "") + "PUsi";
            if (!type || !ee.find(function.c_str()))
                break;                          // no skill, or one that has the text of another
            ps2.call(function.c_str(), {ee.at<uint32_t>(ps2.need("skills") + 4 * uint32_t(skill)), OUT, uint64_t(rank)});
            same(std::string(type) + " rank " + std::to_string(rank));
        }
    for (int port = 0; port < 2; port++) {
        clear();
        {
            PS2Numbers numbers;
            cardTitle(out, port, 0);
        }
        ps2.word("MCA_Port") = uint32_t(port), ps2.word("MCA_Slot") = 0;
        ps2.call("memcardTitle__FPUs", {OUT});
        same("title of the memory card's screens, slot " + std::to_string(port + 1));
    }
    printf("%d texts, %d different\n", compared, wrong);
    fflush(stdout);
    _exit(wrong != 0);
}
