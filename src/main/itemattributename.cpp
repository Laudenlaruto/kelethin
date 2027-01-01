// item::getAttributeName (main/item), on its own.
#include "gameobject.h"
#include "creature.h"

// Part `n` of a text whose parts have a '|' between them.
inline void pipePart(const unsigned short *s, int n, unsigned short *out)
{
    while (n) {
        if (*s == '|')
            n--;
        s++;
    }
    while (*s && *s != '|')
        *out++ = *s++;
    *out = 0;
}

// The second name in a row that begins with "de " gets an "und " before it.
static inline unsigned short *withAnd(unsigned short *name)
{
    if (!item::undEnable)
        return name;
    if (name[0] == 'd' && name[1] == 'e' && name[3] == ' ') {
        if (item::undEnable == 2) {
            static unsigned short und[128];
            ustrcpy(und, "und ");
            ustrcat(und, name);
            return und;
        }
        item::undEnable = 2;
    }
    return name;
}

// The text `key` for the gender `id`: its genders stand one after the other with a '|' between them; -1 is the text as it is.
unsigned short *item::getAttributeName(int id, char *key)
{
    unsigned short all[128];
    unsigned short one[128];
    int parted = 0;
    usprintf(all, textGetString(key), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    if (id == -1) {
        usprintf(one, all, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    } else {
        for (int i = 0; all[i]; i++) {
            if (all[i] == '|')
                parted = 1;
        }
        if (!parted) {
            ustrcpy(one, all);
        } else {
            pipePart(all, id, one);
        }
    }
    if (language == 3 && parted)
        one[ustrlen(one) - 3] = 0;
    return withAnd(one);
}
