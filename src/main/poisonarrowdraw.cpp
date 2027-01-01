// PoisonArrowProjectile::msg_draw (unit main/SkillPoisonArrow), on its own.
#include "skillobjects.h"
#include "monsters.h"
#include "list.h"
#include "vec.h"

void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);
void lightSetAmbientOffset(short *p);
void lightResetOptionalParams(void);

// Draws the arrow (the first global item's model) a little ahead of its position, turned along its heading and lit greenish.
void PoisonArrowProjectile::msg_draw()
{
    Matrix34 mat;
    Point3 off;
    Point3 *p = &pos;
    _modelHeader *model = (_modelHeader *)item::globalItem[0].resource0;
    _texture *tex = (_texture *)item::globalItem[0].resource1;

    off.x = icos(heading) * 8.0f;
    off.y = isin(heading) * 8.0f;
    off.z = 0.0f;
    matMakeTransYaw(&mat, Point3(p->x + off.x, p->y + off.y, p->z), heading - 0x4000);
    short ambient[4] = {0, 0, 0x80, 0};
    lightSetAmbientOffset(ambient);
    modelDraw(model, tex, 1, *p, &mat, 0, -1, 0, 0);
    lightResetOptionalParams();
}
