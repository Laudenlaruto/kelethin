// FireBomblet::msg_draw (main/FireBomblet), on its own with the few declarations it needs: declared in gameobject.h it
// changes the code of unrelated functions (Cyclops::Cyclops, Player::msg_hurt).

#include "gameobject.h"

struct AnimData;
struct AnimationState;
struct _modelHeader;
struct _texture;
struct _drawRecord;

void matIdent(Matrix34 *m);
void matTrans(Matrix34 *m, float x, float y, float z);
void matRot(Matrix34 *m, int axis, short angle);
void lightSetAmbientOffset(short *offset);
void lightSetAmbientOnly();
void lightResetOptionalParams();
_drawRecord *modelDraw(_modelHeader *m, _texture *t, int a, Point3 at, Matrix34 *mat, AnimationState *st,
              unsigned long flags, _drawRecord *rec, int b);

// Lit by the ambient light alone, turned by its heading and its tumble.
void FireBomblet::msg_draw()
{
    Matrix34 mat;
    short amb[4] = {16, 16, 16, 0};
    lightSetAmbientOffset(amb);
    lightSetAmbientOnly();
    matIdent(&mat);
    matTrans(&mat, pos.x, pos.y, pos.z);
    matRot(&mat, 2, heading);
    matRot(&mat, 0, tumble);
    modelDraw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0, pos, &mat, 0, parts, 0, 0);
    lightResetOptionalParams();
}
