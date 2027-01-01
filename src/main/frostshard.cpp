// FrostShard (main/SkillShockOfFrost).
#include "creature.h"

void matRot(Matrix34 *m, int axis, short ang);

#include "frostshard.h"
#include "shockoffrost.h"
// An ice shard, turned against the heading and tilted by its own angle.
void FrostShard::msg_draw()
{
    Matrix34 m;
    matMakeTransYawScale(&m, pos, heading - 0x7FFF, 0.79999495f);
    matRot(&m, 0, (short)tilt);
    short color[4];
    color[0] = 7;
    color[1] = 7;
    color[2] = 0x2A;
    color[3] = 0x80;
    lightSetAmbientColor(color);
    _modelHeader *vif = (_modelHeader *)lumpFindResource("fx.lmp", "iceshard.vif");
    _texture *tex = (_texture *)lumpFindResource("fx.lmp", "iceshard.tex");
    modelDraw(vif, tex, 3, pos, &m, 0, -1, 0, 0);
    lightResetOptionalParams();
}

void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);

// The same shard model, at full size.
void ShockOfFrost::msg_draw()
{
    Matrix34 m;
    matMakeTransYaw(&m, pos, heading - 0x7FFF);
    matRot(&m, 0, (short)tilt);
    short color[4];
    color[0] = 7;
    color[1] = 7;
    color[2] = 0x2A;
    color[3] = 0x80;
    lightSetAmbientColor(color);
    _modelHeader *vif = (_modelHeader *)lumpFindResource("fx.lmp", "iceshard.vif");
    _texture *tex = (_texture *)lumpFindResource("fx.lmp", "iceshard.tex");
    modelDraw(vif, tex, 3, pos, &m, 0, -1, 0, 0);
    lightResetOptionalParams();
}

// The particles of the unit.
#include "particle.h"
ParticleDef shockoffrostParticle1(100, 210, 235, 140, 198, 199, 244, 140, 4.0f, 0.0f, -2.0f, 1, 1, 5, 0);
ParticleDef shockoffrostParticle2(100, 139, 255, 255, 198, 199, 244, 0, 7.0f, 5.0f, -8.3f, 1, 0, 5, 0);
ParticleDef shockoffrostParticle3(255, 255, 255, 255, 150, 150, 150, 0, 7.0f, 5.0f, -8.3f, 1, 1, 5, 0);
