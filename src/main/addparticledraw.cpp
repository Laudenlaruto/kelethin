// AddParticle::draw (main/AutoProp), on its own.
#include "../ptrint.h"
#include "autoprop.h"
#include "lightset.h"

// Lets out its particles, where the prop has it, and moves its light and its halo with it.
void AddParticle::draw(Point3 at, Point3 *offset, int flag)
{
    if (hasParticles && particle) {
        if (flag == 0) {
            frame = frameNm;
        } else if (flag == 1 && emitter.rate < 0) {
            frame = (int)eRand() % (emitter.rate < 0 ? -emitter.rate : emitter.rate);
        } else {
            frame++;
        }
        if (offset) {
            short saved = emitter.pitch;
            emitter.pitch -= iatan2(offset->y, offset->z);
            drawParticleEmitter(at, &def, &emitter, frame, iatan2(offset->y, offset->x), 0, 0, 0);
            emitter.pitch = saved;
        } else {
            drawParticleEmitter(at, &def, &emitter, frame, 0, 0, 0, 0);
        }
        if (flag == 0 || flag == 3) {
            if (once && !emitter.on) {
                particle = 0;
                once = 0;
            }
        }
    }
    if (hasLight && lit) {
        float r = light.radius;
        switch (lightMode) {
        case 0:
            r = (float)lightRadius;
            break;
        case 1:
            if (frameNm > lightTime) {
                float lo = (float)lightRadius;
                float span = (float)(lightEndRadius - lightRadius);
                lightTime = frameNm + lightPeriod;
                r = lo + span * ((float)(int)eRand() * (1.0f / 65536.0f));
            }
            break;
        case 2:
            if (frameNm > lightTime) {
                lightTime = frameNm + lightPeriod;
                lightDir = -lightDir;
                if (lightDir == 1)
                    r = (float)lightRadius;
                else
                    r = (float)lightEndRadius;
            }
            if (lightPeriod)
                r += (float)lightDir * (float)(lightEndRadius - lightRadius) / (float)lightPeriod;
            break;
        case 3:
            if (frameNm > lightTime) {
                lightTime = frameNm + lightPeriod;
                if (r == (float)lightRadius)
                    r = (float)lightEndRadius;
                else
                    r = (float)lightRadius;
            }
            break;
        }
        if (r >= 300.0f)
            r = 299.0f;
        if (r < 0.0f)
            r = 0.0f;
        lightSetValues(&light, at, lightR, lightG, lightB, lightA, r, 0.0f);
    }
    if (hasHalo && lit) {
        float n = ef1Noise((int)(ADDRESS_SEED(this) * 0x19660D + frameNm * 16 + 0x7EFE41));
        int k = (int)(n * 22.0f);
        P_FaceSprite(at, (float)f17C, (float)(haloSize + (k << haloFlicker)), haloR, haloG, haloB, haloA, haloTexture2, 0, 2);
    }
}
