// HammerOfWrath::~HammerOfWrath (unit main/SkillHammerOfWrath), on its own: the HammerOfWrath object is declared only as
// far as its destructor uses it.
#include "gameobject.h"
#include "list.h"

extern signed char wrathHammerCount;

#include "hammerofwrath.h"
// One fewer hammer in flight (never below zero); the two lists release themselves.
HammerOfWrath::~HammerOfWrath()
{
    if (--wrathHammerCount < 0)
        wrathHammerCount = 0;
}
