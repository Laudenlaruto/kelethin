// The game's side of the test of its texts: compiled like the game, with its own headers.
#include "../../src/main/skill.h"
#include "../../src/ptrint.h"
#include "texttest.h"
#include <typeinfo>

extern char *table[];
extern Skill *skills[];
extern int MCA_Port, MCA_Slot;
unsigned short *memcardTitle(unsigned short *buf);

extern "C" const char *nameOfText(int number) { return table[number]; }
extern "C" const unsigned short *textOf(const char *name) { return textGetString((char *)name); }

extern "C" void together(unsigned short *out, const char *name, int first, const char *word, const unsigned short *wide)
{
    float a[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int n = 0;
    unsigned short *text = textGetString((char *)name);
    for (unsigned short *t = text; *t && n < 8; t++)
        if (*t == '%') {
            t++;
            if (*t == 'd' || *t == 'f')
                a[n] = first + n, n++;
            else if (*t == 'c')
                a[n++] = 'A';
            else if (*t == 's')
                a[n++] = TEXT_ARGUMENT(word);
            else if (*t == 'u')
                a[n++] = TEXT_ARGUMENT(wide);
        }
    usprintf(out, text, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
}

extern "C" const char *skillText(unsigned short *out, int skill, int rank)
{
    if (!skills[skill])
        return 0;
    skills[skill]->getRankDescription(out, rank);
    return typeid(*skills[skill]).name();
}

extern "C" void cardTitle(unsigned short *out, int port, int slot)
{
    MCA_Port = port;
    MCA_Slot = slot;
    memcardTitle(out);
}
