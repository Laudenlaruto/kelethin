// srs/VIHSprite: sibling walk. Only the members these functions touch.
#include "vihsprite.h"
#include "vielements.h"

int VIHSprite::Last(int i)
{
    int p = 0x7FFFFFFF;
    int n = nodes[i].child;
    if (n != -1) {
        do {
            p = n;
            n = nodes[p].next;
        } while (n != -1);
    }
    return p;
}
