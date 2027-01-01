// VIHSprite: CalcTransAboutCenter.
#include "vihsprite.h"
#include "viscene.h"

int VIHSprite::CalcTransAboutCenter(const VIMatrix44 &transform, VIScene &scene, VIMatrix44 &result)
{
    if (scene.GetTime() != centerTime)
        UpdateCenterTransform(scene);
    result.Mul(centerTransform, transform);
    return 0;
}
