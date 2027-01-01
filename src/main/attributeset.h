// The magic attributes of an item, read as retail reads them (item::create, the item's info box, the player's timed effects).
#ifndef ATTRIBUTESET_H
#define ATTRIBUTESET_H

#include "item.h"
#include "fieldoffset.h"

struct Attribute {              // item::attribute with its three numbers as an array
    short type;
    short data[3];
};
// item::description from `quantity` on: retail adds 4 to the item before it reads the attributes, so this was an object of its own.
struct AttributeSet {
    char pad00[FIELD_OFFSET(item::description, attributes) - FIELD_OFFSET(item::description, quantity)];
    Attribute attributes[4];    // 0x20
    short type(int i) { return attributes[i].type; }
    short &typeRef(int i) { return attributes[i].type; }        // for playerProcessEffectTimers, which only matches through a reference
    short value(int i) { return attributes[i].data[0]; }
    short data(int i, int which) { return attributes[i].data[which]; }      // one of the three numbers
};
inline AttributeSet *attributesOf(item::description *d) { return (AttributeSet *)&d->quantity; }

// How many attributes the item has.
inline int attributeCount(item::description *d)
{
    int n = 0;
    for (int i = 0; i < 4; i++) {
        if (attributesOf(d)->type(i) != -1)
            n++;
    }
    return n;
}

// The value of the attribute `type`, 0 when the item does not have it.
inline int attributeValue(item::description *d, int type)
{
    for (int i = 0; i < 4; i++) {
        if (attributesOf(d)->type(i) == type)
            return attributesOf(d)->value(i);
    }
    return 0;
}

// The same for one of its three numbers.
inline int attributeData(item::description *d, int type, int which)
{
    for (int i = 0; i < 4; i++) {
        if (attributesOf(d)->type(i) == type)
            return attributesOf(d)->data(i, which);
    }
    return 0;
}

// Stores the attribute in the slot that already holds `type`, else in the first free one. Returns whether there was one.
// (setAttribute of attribute.h, which the attacks of the monsters and the spells use, goes by the item itself.)
inline bool giveAttribute(item::description *d, int type, int value, int v1, int v2)
{
    for (int i = 0; i < 4; i++) {
        if (attributesOf(d)->type(i) == -1 || attributesOf(d)->type(i) == type) {
            attributesOf(d)->attributes[i].type = type;
            attributesOf(d)->attributes[i].data[0] = value;
            attributesOf(d)->attributes[i].data[1] = v1;
            attributesOf(d)->attributes[i].data[2] = v2;
            return true;
        }
    }
    return false;
}

#endif
