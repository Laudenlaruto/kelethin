// PhIce's constructor (unit main/Prop), on its own: Ice::msg_run in gutchunk.cpp has it inlined, and an inline definition
// there would drop this out-of-line copy.
#include "gameobject.h"

PhIce::PhIce(Point3 pos, char *lump, char *model, char *texture, long drawFlags, int c)
    : PhProp(pos, lump, model, texture, drawFlags, c, 0, 1.0f)
{
    hits = 0;
    age = 0;
}
