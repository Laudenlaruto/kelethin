// ExplodeArrowProjectile::msg_draw (unit main/ExplodeArrowProjectile), on its own.
#include "skillobjects.h"
#include "monsters.h"
#include "list.h"
#include "vec.h"

void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);

// Draws the arrow (the first global item's model) at its position, turned along its heading.
void ExplodeArrowProjectile::msg_draw()
{
    Matrix34 mat;
    _modelHeader *model = (_modelHeader *)item::globalItem[0].resource0;
    _texture *tex = (_texture *)item::globalItem[0].resource1;
    matMakeTransYaw(&mat, pos, heading - 0x4000);
    modelDraw(model, tex, 1, pos, &mat, 0, -1, 0, 0);
}
