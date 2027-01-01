// HolyBolt::msg_draw (unit main/SkillDismissUndead), on its own.
#include "gameobject.h"
#include "creature.h"
#include "item.h"
#include "resource.h"
#include "vec.h"
#include "math3d.h"

extern char D_00486500[];       // "fx.lmp", as a name: written out it lands behind the guards of the two maps, retail has it before them

void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void lightResetOptionalParams();
void matRot(Matrix34 *m, int axis, short ang);

// Draws the spinning skull with its halo and a bluish ambient light.
void HolyBolt::msg_draw()
{
    static ResourceMap skullVif(D_00486500, "skull.vif");
    static ResourceMap skullTex(D_00486500, "skull.tex");
    _modelHeader *model = (_modelHeader *)skullVif.get();
    _texture *tex = (_texture *)skullTex.get();
    HaloDef halo[2] = {{{0, 0, 168, 100}, 800.0f}, {{60, 60, 0, 100}, 400.0f}};
    modelSetHalo(halo, 2);
    short ambient[4] = {51, 59, 128, 48};       // while the skull is drawn
    lightSetAmbientOffset(ambient);
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading + 0x4000);
    matRot(&mat, 0, (short)(frameNm << 10));
    modelDraw(model, tex, 3, pos, &mat, 0, -1, 0, 0);
    lightResetOptionalParams();
}
