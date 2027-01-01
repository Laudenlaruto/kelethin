// Gold::msg_draw (main/Prop), on its own.
#include "gameobject.h"
#include "animationstate.h"
#include "resource.h"
#include "vec.h"

extern ResourceMap goldModel;
extern ResourceMap goldTex;
extern _texture *haloTexture1;
extern _texture *haloTexture2;
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);

inline int smaller(int a, int b) { return a < b ? a : b; }

// The next random number of an object, 0 to 65535 (as eRand).
inline int roll(GameObject *o)
{
    o->seed = o->seed * 0x19660D + 0x3C6EF35F;
    return o->seed >> 16;
}

// A direction by chance: a point of the unit ball, with the chance of the object.
inline Point3 randomInBall(GameObject *o)
{
    float x, y, z;
    do {
        x = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
        y = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
        z = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
    } while (x * x + y * y + z * z > 1.0f);
    Point3 v;
    v.z = z;
    v.y = y;
    v.x = x;
    return v;
}

// Draws the pile: as many coins of the model as it is worth, the more it is worth the brighter its glow, and from eleven pieces on five sparks that come
// and go, each time in another place.
void Gold::msg_draw()
{
    if (!amount)
        return;
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading);
    int coins = amount < 63 ? amount : 62;
    _modelHeader *model = (_modelHeader *)goldModel.get();
    _texture *texture = (_texture *)goldTex.get();
    modelDraw(model, texture, 1, pos, &mat, &anim, (1UL << (coins + 1)) - 1, 0, 0);
    int worth = smaller(amount, 50);
    int bright = amount + 4;
    bright = bright < 26 ? bright : 25;
    int age = frameNm - createdFrame - 20;
    bright = age < bright ? age : bright;
    bright = bright < 0 ? 0 : bright;
    P_FaceSprite(pos, 12.0f, worth * 114 + 6900, 255, 200, 50, bright, haloTexture2, 0, 2);
    if (amount <= 10)
        return;
    for (int i = 0; i < 5; i++) {
        int n = frameNm + i * 12;
        int t = n - n / 60 * 60;
        if (t == 59) {
            sparks[i] = pos + randomInBall(this) * 8.0f + Point3(0.0f, 0.0f, 8.0f);
            t = 0;
        }
        int away = t - 30;
        away = away < 0 ? -away : away;
        P_FaceSprite(sparks[i], 12.0f, (int)((1.0f - away * 0.033333335f) * 2000.0f), 255, 200, 50, bright * 2, haloTexture1, (frameNm << 12) + (i << 15), 2);
    }
}
