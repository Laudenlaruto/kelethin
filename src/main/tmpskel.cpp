// Unit main/Skeleton.
#include "monsters.h"
#include "fx.h"

extern GameObject::resourceMap skeletonResMap[];    // the weapon, shield and helmet models of the skeletons
// Whatever a creature fights is its enemy (one more than that says); besides, a skeleton that is not charmed fights the
// other skeletons of the opposite side (f3CC 1 and 2).
int Skeleton::isEnemy(GameObject *other)
{
    int result = 0;
    int r = Creature::isEnemy(other);
    if (r)
        result = r + 1;
    if (other) {
        if (result == 0) {
            if (typeid(*other) == typeid(Skeleton)) {
                if (!(other->flags & 8)) {
                    if (charmTimer == 0) {
                        if (f3CC == 2 && ((Skeleton *)other)->f3CC == 1) {
                            result = 1;
                        } else {
                            int c = (signed char)(unsigned char)f3CC;
                            if (c == 1) {
                                if (((Skeleton *)other)->f3CC == 2)
                                    result = c;
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

// Draws it (the weapon effect of its attacks first while it carries its sword), then the sword on top.
