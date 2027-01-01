// BlindingLightEffect::msg_run (unit main/SkillBlindingLight).
#include "skillobjects.h"
#include "vec.h"

extern ParticleDef blindinglightParticle1;

// Sprays twelve sparks inside the light's radius each frame, then deletes itself once the light is out.
void BlindingLightEffect::msg_run()
{
    if (frameNm < endFrame) {
        for (int i = 0; i < 12; i++) {
            int a = eRand();
            Point3 *at = &pos;
            Point3 p;
            float c = icos(a);
            float rx = (float)(int)eRand() * 0.0000152587890625f;
            rx *= (float)reach;
            p.x = c * rx;
            float s = isin(a);
            float ry = (float)(int)eRand() * 0.0000152587890625f;
            ry *= (float)reach;
            p.y = s * ry;
            p.z = (float)(int)eRand() * 0.0000152587890625f * 11.99984074f;
            p.x += at->x;
            p.y += at->y;
            p.z += at->z;
            Point3 vel;
            vel.x = 0;
            vel.y = 0;
            vel.z = 108.870644f;
            P_AddParticle(&blindinglightParticle1, &p, &vel, 0.0f);
        }
    } else {
        delete this;
    }
}
