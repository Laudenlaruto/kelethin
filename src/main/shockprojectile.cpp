// ShockProjectile (main/ShockProjectile).
#include "skillbase.h"
#include "creature.h"
#include "innoruuk.h"

// A grey flare that fades over its last 300 frames and wobbles with the frame counter.
void ShockProjectile::msg_draw()
{
    float fade = (endFrame - frameNm + 300) * 0.033333332f;
    if (fade > 1.0f)
        fade = 1.0f;
    float wobble = isin(frameNm % 0x8000 * 0x1DD7);
    float size = fade * 15152.0f;
    int a = (int)(size * 0.195006f);
    P_FaceSprite(pos, 0.0f, (float)(int)(size + wobble * (float)a), 0x80, 0x80, 0x80, (int)(fade * 128.0f),
                 haloTexture5, (short)(frameNm << 10), 1);
}

// Whether obj is already one of the targets this bolt has chained to.
int ShockProjectile::alreadyChained(GameObject *obj)
{
    ShockChainLink *node = (ShockChainLink *)list54.first;
    int result = 0;
    if (node) {
        do {
            result = 1;
            if (node->target == obj)
                return result;
            node = node->next;
        } while (node);
    }
    return 0;
}

ShockProjectile::~ShockProjectile() {}

#include "list.h"
#include "vec.h"

#include "lightset.h"

float sqrtf(float x);

void objectAddToRunList(GameObject *o);

// Lights up in blue-green, hums, and works out how many targets the skill lets it chain through.
ShockProjectile::ShockProjectile(Point3 at, short heading, GameObject *caster, Skill *skill, int rank) : GameObject(at, 0, 0),
      light(at, 0, 0xE1, 0x140, -0x20, 156.0f, 0.0f)
{
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_shock.anm"), caster, 1.0f);
    flags |= 1;
    this->heading = heading;
    endFrame = frameNm;
    this->skill = skill;
    this->rank = rank;
    radius = 12.0f;
    if (caster)
        listOnewayLink(&list194,LINKS(caster), caster);
    depth0 = 0;
    range = 341.0f;
    Point3 *d = &dir;
    float c = icos(this->heading);
    float s = isin(this->heading);
    float inv = 1.0f / sqrtf(c * c + s * s);
    d->x = c * inv;
    d->y = s * inv;
    d->z = 0.0f;
    dir.x *= range * 0.016666666f;
    dir.y *= range * 0.016666666f;
    maxDepth = this->skill->evaluateRampAtRank(1, this->rank, &list194) + 1;
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_shock.anm"), this, 1.0f);
}

// Picks the nearest unchained object of the list at 0x50 within range and links it, then goes on from there until the depth is spent.
void ShockProjectile::buildShockChainList(Point3 *from)
{
    if (depth != maxDepth) {
        ListNode *n = list50.first;
        float best = 99980000.0f;
        GameObject *pick = 0;
        while (n) {
            GameObject *o = (GameObject *)n->object;
            if (o && !(o->flags & 8)) {
                Point3 *p = &o->pos;
                float dx = p->x - from->x;
                float dy = p->y - from->y;
                float d = dx * dx + dy * dy;
                if (d < rangeSq && d < best && !alreadyChained(o)) {
                    best = d;
                    pick = o;
                }
            }
            n = n->next;
        }
        if (pick) {
            listOnewayLink(&list54, LINKS(pick), pick);
            if (maxDepth) {
                depth++;
                buildShockChainList(&pick->pos);
                buildShockChainList(from);
            }
        }
    }
}
