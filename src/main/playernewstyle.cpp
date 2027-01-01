// main/Player's runNewStyleSpells, in a file of its own: in player.cpp it would change how the address of player[] is made in four functions.
#include "net.h"
#include "item.h"
#include "player.h"
#include "pad.h"
#include "gameobject.h"
#include "vec.h"

extern float lightInc[];                // per player: how fast the glow of the spell effect and its opacity change
extern int spellAlphaInc[];
int animFindComponentWithFlags(AnimationState *a, int flags);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir, float scale);

// The smaller of two, by the EE's own instruction (as in camera.cpp).
// FAKEMATCH: min.s through inline assembly; retail (0x196bb8..0x196bd4) loads the 1.0f after the constant of the next statement, a
// minimum in C++ loads it before in every form tried. Everything else is exact.
static inline float minF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// While a special attack is held, the middle of the weapon's two attachment points is handed to runSpells; when it is let go (or the
// energy ran out) the glow of the spell effect starts to fade, its animation component is capped and the spell that was running is
// deleted.
void Player::runNewStyleSpells(struct pad *p)
{
    Point3 at;
    Point3 a;
    Point3 b;
    modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 0, &a, 0, 1.0f);
    modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 1, &b, 0, 1.0f);
    at = (a + b) * 0.5f;
    runSpells(at);
    if (!(p->buttons & player[slot].spellButtons) || action != PLAYER_SPECIAL_ATTACK || player[slot].energy.current <= 0.0f) {
        int comp = animFindComponentWithFlags(&animation, 0x8000);
        if (comp < 0 || animation.slots[comp].weightIn >= 1.0f) {
            spellAlphaInc[slot] = -1;
            lightInc[slot] = -0.05f;
            if (comp >= 0) {
                animation.slots[comp].weightOut = minF(animation.slots[comp].weightOut, 1.0f);
                animation.slots[comp].weightOutStep = -0.05833333f;
            }
            castStage = 0;
            if (action == PLAYER_SPECIAL_ATTACK)
                action = PLAYER_IDLE;
            if (castSpell.first && castSpell.first->object)
                delete (Spell *)castSpell.first->object;
        }
    }
}
