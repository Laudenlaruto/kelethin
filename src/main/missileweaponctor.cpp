// MissileWeapon's constructor (unit main/Prop), on its own: retail has Projectile's constructor inlined in it, and an
// inline definition would drop the out-of-line copy from prop.cpp.
// NOT registered (303/330 instructions identical, same size): the order of the light's float stores (radius/intensity
// vs worldRadius/worldDirZ), of the blue light's colour stores, and the stray a2 of the P_StartTrail call still differ.
#include "gameobject.h"
#include "animationstate.h"
#include "resource.h"
#include "light.h"
#include "item.h"

void objectAddToRunList(GameObject *o);
int soundPlaySound(_vagHeader *snd, Point3 *at, float rate, float volume, float delay);
short P_StartTrail(int f406, int width, float seconds, int flags, int r, int g, int b, int a);
void P_ExtendTrail(int id, Point3 at);


inline Projectile::Projectile(Point3 at, GameObject *owner, resourceMap *res) : GameObject(at, res, 0)
{
    flags |= 0x4081;
    f50 = 0;
    radius = 12.0f;
    if (owner)
        listOnewayLink(&this->owner, &owner->list00, owner);
}

#include "lightset.h"

// A thrown weapon / spell missile of `kind` (0..6): the five hit slots, a light (orange; blue for kinds 5 and 6, off for
// 0 and 3), the launch sound of the kind, and for kind 0 a particle trail unless the item (desc) has one of the effects
// 0x15/0x16/0x18; a..f are the members damageMin to hurtKinds, shot the voice played at the start (`voice`), hit the one kept for the
// impact (hitSound).
MissileWeapon::MissileWeapon(int kind, _modelHeader *model, _texture *tex, Point3 at, Point3 dir, int h,
                             Creature *owner, _vagHeader *shot, _vagHeader *hit, int a, int b, int c, int d, int e,
                             int f, item::description *desc)
    : Projectile(at, owner, 0),
      light(at, 0xFF, 0x9B, 0, -0x20, 168.0f, 0)
{
    c28 = 0x48;
    spinAxis = 0;
    spinAngle = 0;
    spinSpeed = 0;
    this->kind = kind;
    if (kind == 5 || kind == 6) {
        light.colR = light.worldCol[0] = 0;
        light.colG = light.worldCol[1] = 0x9B;
        light.colB = light.worldCol[2] = 0xFF;
    }
    if (this->kind == 2)
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_explarrow.anm"), this, 1.0f);
    else if (this->kind == 1)
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_firearrow.anm"), this, 1.0f);
    else if (this->kind == 5)
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_icearrow.anm"), this, 1.0f);
    else if (this->kind == 6)
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_shkarrow.anm"), this, 1.0f);
    if (this->kind == 0 || this->kind == 3)
        lightDeactivate(&light);
    int hasEffect = 0;
    if (desc && desc->entry && (getAttribute(desc, 0x18) || getAttribute(desc, 0x16) || getAttribute(desc, 0x15))) {
        trail = 0;
        hasEffect = 1;
    }
    if (!hasEffect && this->kind == 0 && !(levelFlags & 0x100)) {
        trail = P_StartTrail(1, 0x7A, 0.151f, 0, 0x80, 0x80, 0x80, 0x20);
        P_ExtendTrail(trail, pos);
    }
    damageMin = a;
    damageMax = b;
    fDC = c;
    fE0 = d;
    skill = e;
    hurtKinds = f;
    velocity = dir;
    result = 0;
    firstDraw = 1;
    heading = h;
    this->model = model;
    texture = tex;
    weapon = desc;
    flags |= 0x4001;
    endFrame = frameNm + 300;
    shadowBall = 0;
    objectAddToRunList(this);
    active = 1;
    if (shot)
        this->voice = soundPlaySound(shot, &pos, 1.0f, 1.0f, 0.0f);
    else
        voice = 0;
    hitSound = hit;
}
