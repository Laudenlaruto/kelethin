// item::getName (main/item), on its own.
#include "gameobject.h"
#include "creature.h"

// The name of an item as it is shown: with what its magic adds before and after it, in the order and the gender of the language, or without (full 0).
unsigned short *item::getName(description *d, int full)
{
    static unsigned short name[240];
    name[0] = 0;
    if (!full || (d->flags & 0x200)) {
        char key[200];
        sprintf(key, "%s_name", d->entry->name);
        ustrcat(name, textGetString(key));
        findAndStripGender(name);
        return name;
    } else {
        char key[200];
        strcpy(key, d->entry->name);
        char *plus = strchr(key, '+');
        if (plus)
            *plus = 0;
        sprintf(key, "%s_name", key);
        ustrcat(name, textGetString(key));
        int gender = findAndStripGender(name);
        int g;
        name[0] = 0;
        if (!d->entry)
            return name;
        if (!d->entry->name)
            return name;
        switch (language) {
        case 4: {
            char key[200];
            strcpy(key, d->entry->name);
            char *plus = strchr(key, '+');
            if (plus)
                *plus = 0;
            sprintf(key, "%s_name", key);
            ustrcat(name, textGetString(key));
            g = findAndStripGender(name);
            if (d->prefix != 0xFF) {
                if (g == 1) {
                    usprintf(name, getAttributeName(0, prefixTable[d->prefix].name), 0, 0, 0, 0, 0, 0, 0, 0);
                    ustrcat(name, " ");
                } else if (g == 2) {
                    usprintf(name, getAttributeName(1, prefixTable[d->prefix].name), 0, 0, 0, 0, 0, 0, 0, 0);
                    ustrcat(name, " ");
                } else if (g == 4) {
                    usprintf(name, getAttributeName(3, prefixTable[d->prefix].name), 0, 0, 0, 0, 0, 0, 0, 0);
                    ustrcat(name, " ");
                } else {
                    usprintf(name, getAttributeName(2, prefixTable[d->prefix].name), 0, 0, 0, 0, 0, 0, 0, 0);
                    ustrcat(name, " ");
                }
                ustrcat(name, textGetString(key));
                findAndStripGender(name);
            }
            if (d->suffix != 0xFF) {
                ustrcat(name, " ");
                ustrcat(name, textGetString(suffixTable[d->suffix].name));
            }
            break;
        }
        case 3: {
            char key[200];
            strcpy(key, d->entry->name);
            char *plus = strchr(key, '+');
            if (plus)
                *plus = 0;
            sprintf(key, "%s_name", key);
            ustrcat(name, textGetString(key));
            g = findAndStripGender(name);
            if (d->prefix != 0xFF) {
                ustrcat(name, " ");
                if (g == 4)
                    ustrcat(name, getAttributeName(3, prefixTable[d->prefix].name));
                else if (g == 2)
                    ustrcat(name, getAttributeName(1, prefixTable[d->prefix].name));
                else if (g == 3)
                    ustrcat(name, getAttributeName(2, prefixTable[d->prefix].name));
                else if (g == 1)
                    ustrcat(name, getAttributeName(0, prefixTable[d->prefix].name));
                else
                    ustrcat(name, getAttributeName(-1, prefixTable[d->prefix].name));
            }
            if (d->suffix != 0xFF) {
                ustrcat(name, " ");
                ustrcat(name, textGetString(suffixTable[d->suffix].name));
            }
            break;
        }
        default: {
            if (d->prefix != 0xFF) {
                ustrcat(name, getAttributeName(gender, prefixTable[d->prefix].name));
                ustrcat(name, " ");
            }
            char key[200];
            strcpy(key, d->entry->name);
            char *plus = strchr(key, '+');
            if (plus)
                *plus = 0;
            sprintf(key, "%s_name", key);
            ustrcat(name, textGetString(key));
            findAndStripGender(name);
            if (d->suffix != 0xFF) {
                ustrcat(name, " ");
                ustrcat(name, textGetString("of"));
                ustrcat(name, " ");
                ustrcat(name, getAttributeName(gender, suffixTable[d->suffix].name));
            }
            return name;
        }
        }
    }
    return name;
}
