// UnholyAura::msg_run (main/Container), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

void P_FaceSprite(Point3 at, float size, float spin, int r, int g, int b, int a, _texture *tex, short blend, int mode);
extern ParticleDef unholyAuraParticle;
extern _texture *haloTexture6;

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// A ring of particles closes in on the creature in the first half second; then rings of halos glow around it, until its effect 12 is over and they fade.
void UnholyAura::msg_run()
{
    if (!this->owner.first)
        return;
    Creature *owner = (Creature *)this->owner.first->object;
    if (!owner->timers[12])
        fading = 1;
    float turns = 357.474f;
    int from, to;
    if (fading == 1)
        glow -= 4.2666665f;
    if (frameNm - startFrame < 30.0f) {
        int turn = (int)((startFrame - frameNm) * turns);
        from = turn - 0x4000;
        to = turn + 0xC000;
        for (int a = from; a < to; a += 0x2000) {
            float r = (startFrame - frameNm) * 1.225f;
            Point3 v(0.0f, 0.0f, 0.0f);
            Point3 at = pos + Point3(r * icos(a), r * isin(a), 0.0f);
            P_AddParticle(&unholyAuraParticle, &at, &v, 0.0f);
            for (int i = 0; i < 3; i++) {
                at += Point3(randf(this), randf(this), 0.0f);
                P_AddParticle(&unholyAuraParticle, &at, &v, 0.0f);
            }
        }
    }
    if (frameNm - startFrame < 60.0f)
        glow += 2.1333333f;
    for (int i = 0; i > -30; i--) {
        int age = frameNm - startFrame;
        if (age > 64)
            age = 64;
        int turn = (int)(i * turns);
        from = turn - 0x4000;
        to = turn + 0xC000;
        int alpha = (int)(glow - 64.0f + age - i * 4 + -128.0f - i * isin(frameNm << 9));
        if (alpha < 0)
            alpha = 0;
        for (int a = from; a < to; a += 0x2000)
            P_FaceSprite(owner->pos + Point3(i * icos(a), i * isin(a), 0.0f), 6.0f, 3322.0f, -(i * 2), 25, -(i * 2), alpha, haloTexture6, 0, 2);
    }
    from = -0x4000;
    to = 0xC000;
    for (int a = from; a < to; a += 0x1D1) {
        int age = frameNm - startFrame;
        if (age > 96)
            age = 96;
        int alpha = (int)(glow - 96.0f + age - isin(frameNm << 9) * -30.0f);
        if (alpha < 0)
            alpha = 0;
        P_FaceSprite(owner->pos + Point3(-30.0f * icos(a), -30.0f * isin(a), 0.0f), 6.0f, 3322.0f, 64, 25, 64, alpha, haloTexture6, 0, 2);
    }
    for (int a = from; a < to; a += 0x438) {
        int alpha = (int)(glow - isin(frameNm << 9) * -15.0f + -64.0f);
        if (alpha < 0)
            alpha = 0;
        P_FaceSprite(owner->pos + Point3(-15.0f * icos(a), -15.0f * isin(a), 0.0f), 6.0f, 3322.0f, 64, 25, 64, alpha, haloTexture6, 0, 2);
    }
    if (glow <= 0.0f && fading == 1)
        delete this;
}
