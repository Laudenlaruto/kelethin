// FireStormFlare (main/SkillFireStorm): the boulders a firestorm throws.
#include "skillobjects.h"
#include "creature.h"

void lightSetAmbientOnly();

void FireStormFlare::msg_draw()
{
    Matrix34 m;
    if (!landed) {
        short off[4] = {200, 0, -150, 50};
        lightSetAmbientOffset(off);
        lightSetAmbientOnly();
        matMakeTransYawScale(&m, pos, 0, size * 0.85f);
        _modelHeader *vif = (_modelHeader *)lumpFindResource("fx.lmp", "boulder.vif");
        _texture *tex = (_texture *)lumpFindResource("fx.lmp", "boulder.tex");
        modelDraw(vif, tex, 3, pos, &m, 0, -1, 0, 0);
        lightResetOptionalParams();
    }
}
