// VICSprite::SetDefaultEntries: an animation that a character does not have is replaced by one it has.
#include "vicsprite.h"

int VICSprite::SetDefaultEntries()
{
    for (int i = 0; i < 66; i++) {
        if (animations[i].animation[0] != -1)
            continue;
        switch (i) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 34:
        case 37:
        case 38:
        case 39:
        case 45:
        case 46:
            animations[i] = animations[0];
            break;
        case 65:
            if (race == 9) {
                    animations[i] = animations[0];
                animations[i].type = VIPLAYBACK_ONCE;
            } else if (animations[41].animation[0] != -1) {
                animations[i] = animations[41];
                animations[i].speed *= 0.5f;
            } else {
                animations[i] = animations[0];
            animations[i].type = VIPLAYBACK_ONCE;
            }
            animations[i].sound[0] = animations[i].sound[1] = -1;
            break;
        case 7:
        case 56:
        case 57:
        case 59:
        case 60:
        case 61:
        case 63:
        case 64:
            animations[i] = animations[0];
            animations[i].type = VIPLAYBACK_ONCE;
            break;
        case 23:
        case 25:
        case 26:
        case 28:
        case 29:
        case 31:
        case 33:
        case 35:
        case 41:
        case 42:
        case 43:
        case 44:
        case 50:
        case 51:
        case 52:
        case 53:
            if (animations[23].animation[0] != -1)
                animations[i] = animations[23];
            else
                animations[i] = animations[0];
            break;
        case 22:
        case 24:
        case 27:
        case 30:
        case 32:
        case 36:
        case 40:
            if (animations[22].animation[0] != -1)
                animations[i] = animations[22];
            else if (animations[23].animation[0] != -1)
                animations[i] = animations[23];
            else
                animations[i] = animations[0];
            break;
        }
    }
    return 0;
}
