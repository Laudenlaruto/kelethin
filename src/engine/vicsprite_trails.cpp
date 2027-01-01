// VICSprite::ProcessWeaponTrails: the trail that a weapon leaves behind in an attack.
#define VIMATRIX44_CTOR
#include "viscene.h"
#include "vicsprite.h"
#include "vitrailfx.h"
#include "vicamera.h"

VITrailFx *VITrailFxBegin(long time, int steps, float seconds);

int VICSprite::ProcessWeaponTrails(VICamera &camera, VIScene &scene, VIMatrix44 &matrix)
{
    VIVect3 from;
    VIVect3 to;
    VIMatrix44 unused;          // retail runs its constructor and destructor
    VIMatrix44 center;
    VIMatrix44 place;
    VIMatrix44 transform;
    if (!trailLook.slot)
        return 0;
    if (scene.GetTime() - trailTime < 50)
        return 0;
    if (trail && trailAction != -1 && trailAction != lastAction) {
        VITrailFxEnd(trail);
        trail = 0;
    }
    int slot;
    switch (playing[0].animation) {
    case 23:
    case 25:
    case 26:
    case 28:
    case 29:
    case 41:
    case 42:
    case 44:
        slot = 0;
        break;
    case 22:
    case 24:
    case 27:
    case 40:
        slot = 1;
        break;
    case 30:
        slot = 2;
        break;
    default:
        return 0;
    }
    if (lastAction != trailAction || lastAction == -1) {
        trail = VITrailFxBegin(scene.GetTime(), 25, 0.4f);
        if (!trail)
            return -1;
        trailAction = lastAction;
    }
    place.Mul(matrix, camera.viewToWorld);
    CalcTransAboutCenter(place, scene, center);
    int found = 0;
    if (attached[slot] != -1) {
        int sprite = GetAttachSprite(attached[slot]);
        if (scene.GetSpriteType(sprite) == VISPRITE_GROUP) {
            VIGroupSprite *group = (VIGroupSprite *)scene.Sprite(sprite);
            for (int i = 0; i < group->count; i++) {
                int member = group->members[i].sprite;
                if (scene.GetSpriteType(member) == VISPRITE_POINT) {
                    VIPointSprite *point = (VIPointSprite *)scene.Sprite(member);
                    group->CalcMemberTransform(i, transform);
                    place.Mul(transform, nodes[items[slot].node].place);
                    transform.Mul(place, center);
                    if (point->pointType == 0) {
                        from.Set(transform.row[3].x, transform.row[3].y, transform.row[3].z);
                        found++;
                    } else if (point->pointType == 1) {
                        to.Set(transform.row[3].x, transform.row[3].y, transform.row[3].z);
                        found++;
                    }
                    if (found == 2) {
                        trail->AddSegment(from, to, trailLook.color, VIColor32F(0.0f, 0.0f, 0.0f, 1.0f));
                        break;
                    }
                }
            }
        }
    }
    return 0;
}
