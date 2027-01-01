// ShockOfFrost::~ShockOfFrost (unit main/SkillShockOfFrost), on its own.
#include "gameobject.h"
#include "creature.h"
#include "list.h"
#include "light.h"

void lightDeactivate(Light *l);

#include "shockoffrost.h"
// Takes its light off the grid; the lists and the projectile go with it.
ShockOfFrost::~ShockOfFrost()
{
    lightDeactivate(&light);
}
