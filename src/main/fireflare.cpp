// FireFlare (main/FireFlare): the boulder a fire flare throws.
#include "skillobjects.h"
#include "creature.h"

void lightSetAmbientOnly();
void objectAddToRunList(GameObject *o);
class Skill;

FireFlare::FireFlare(Point3 at, int a, Creature *c, Skill *s, short b) : GameObject(at, 0, 0)
{
    flags |= 0x421D;
    caster = c;
    skill = s;
    rank = a;
    pos = at;
    radius = 24.0f;
    angle = b;
    hidden = 0;
    ring = 0;
    objectUpdateInGrid(this);
    objectAddToRunList(this);
}

void FireFlare::msg_draw()
{
    Matrix34 m;
    if (!hidden) {
        short off[4] = {200, 0, -150, 50};
        lightSetAmbientOffset(off);
        lightSetAmbientOnly();
        matMakeTransYawScale(&m, pos, 0, 0.850001f);
        _modelHeader *vif = (_modelHeader *)lumpFindResource("fx.lmp", "boulder.vif");
        _texture *tex = (_texture *)lumpFindResource("fx.lmp", "boulder.tex");
        modelDraw(vif, tex, 3, pos, &m, 0, -1, 0, 0);
        lightResetOptionalParams();
    }
}
