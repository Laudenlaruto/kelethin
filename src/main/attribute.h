// The attributes of an item description, as the attacks of the monsters and the spells set them.
#ifndef ATTRIBUTE_H
#define ATTRIBUTE_H

#include "item.h"

// Sets attribute `type` of `d` in the first slot that is free or already has that type.
inline void setAttribute(item::description *d, int type, int value, int v1, int v2)
{
    for (int i = 0; i < 4; i++) {
        item::attribute *a = d->attributes;
        if (a[i].type == -1 || a[i].type == type) {
            a[i].type = type;
            d->attributes[i].value = value;
            d->attributes[i].v1 = v1;
            d->attributes[i].v2 = v2;
            break;
        }
    }
}

inline void clearAttributes(item::description *d)
{
    for (int i = 0; i < 4; i++)
        d->attributes[i].type = -1;
}

#endif
