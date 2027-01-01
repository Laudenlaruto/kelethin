// item::getDamageRangeAll (main/item), on its own.
#include "gameobject.h"
#include "creature.h"

// The value `n` of the magic `type` that an item has.
inline int attributeValue(item::description *d, int type, int n)
{
    for (int i = 0; i < 4; i++) {
        if (d->attributes[i].type == type)
            return (&d->attributes[i].value)[n];
    }
    return 0;
}

// The least and the most damage of a weapon: with what its magic adds in percent and, with `all`, the fire, cold and lightning.
void item::getDamageRangeAll(description *d, int *lo, int *hi, int all)
{
    float least = d->entry->damageMin;
    float most = d->entry->damageMax;
    if (getAttribute(d, 35)) {
        float more = getAttribute(d, 35) * 0.01f + 1.0f;
        least *= more;
        most *= more;
    }
    if (all) {
        if (getAttribute(d, 21)) {
            least += attributeValue(d, 21, 0);
            most += attributeValue(d, 21, 1);
        }
        if (getAttribute(d, 22)) {
            least += attributeValue(d, 22, 0);
            most += attributeValue(d, 22, 1);
        }
        if (getAttribute(d, 24)) {
            least += attributeValue(d, 24, 0);
            most += attributeValue(d, 24, 1);
        }
    }
    least = (int)(least * getDamageMultiplier(d) + 0.5f);
    most = (int)(most * getDamageMultiplier(d) + 0.5f);
    *lo = (int)least;
    *hi = (int)most;
}
