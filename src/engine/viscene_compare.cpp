// VISceneDisplayElem::Compare.
#include "viscene.h"

int VISceneDisplayElem::Compare(const void *a, const void *b)
{
    const VISceneDisplayElem *x = (const VISceneDisplayElem *)a;
    const VISceneDisplayElem *y = (const VISceneDisplayElem *)b;

    if (x->actor == -1) {
        if (y->actor != -1)
            return -1;
    } else if (y->actor == -1) {
        return 1;
    }
    if (x->zone < y->zone)
        return -1;
    if (x->zone > y->zone)
        return 1;
    if (x->sprite < y->sprite)
        return -1;
    return x->sprite != y->sprite;
}
