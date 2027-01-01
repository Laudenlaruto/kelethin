// VIAtmosphere::ProcessWeather: moves the drops, which stay in a cube round the camera.
#include "../ptrint.h"
#include "vicamera.h"
#include "viscene.h"
#include "visounddevice.h"
#include "viatmosphere.h"
#include "viwalkcollide.h"

#define RANDOM() (((rand() * 131) & 0xFF) * (1.0f / 255.0f))

void VIAtmosphere::ProcessWeather(VIScene &scene, VICamera &camera)
{
    if (lavastormIntensity > 0.0f)
        ProcessLavastorm(scene, camera);
    if (intensity == 0.0f)
        return;

    VIVect3 step;
    VICollRay ray;
    WeatherFilter filter;
    VIVect3 top;
    VIVect3 bottom;
    VIVect3 ahead;
    VIEnvRay water;
    int i;

    int count = (int)(intensity * dropCapacity);
    int first = (int)(count * effectMix);
    ahead = camera.direction;
    ahead *= 5.0f;
    step = ahead;
    step += camera.location;
    top = step;
    step -= dropOffset;
    dropOffset = top;
    if (step.x > boxSize || step.y > boxSize || step.z > boxSize) {
        step.Set(0.0f, 0.0f, 0.0f);
        for (i = 0; i < dropCapacity; i++) {
            top = drops[i].position;
            top.y += 5000.0f;
            bottom = drops[i].position;
            bottom.y -= 5000.0f;
            top += dropOffset;
            bottom += dropOffset;
            ray.Init(top, bottom);
            water.Init(top, bottom, 15);
            if (scene.Collide(ray, filter)) {
                VIVect3 hit = ray.GetHitPoint();
                drops[i].onWater = 0;
                if (scene.Collide(water)) {
                    VIVect3 surface = water.GetHitPoint();
                    if (surface.y > hit.y) {
                        hit = surface;
                        drops[i].onWater = 1;
                    }
                }
                drops[i].floor = hit.y;
                drops[i].position.y = hit.y - dropOffset.y;
                drops[i].position.y = boxSize * 0.5f + (drops[i].position.y - boxSize * 0.5f) * RANDOM();
            }
        }
    }

    int phases = (int)phase;
    float frames = time * 60.0f;
    phase += time * 10.0f;
    if (phase > 64.0f)
        phase -= 64.0f;
    float half = boxSize * 0.5f;
    for (i = 0; i < dropCapacity; i++) {
        int kind = i < first;
        int which = (phases + i) & 63;
        drops[i].position.x += (noise[which].x * turbulence[kind].x + falling[kind].x) * frames;
        drops[i].position.y += (noise[which].y * turbulence[kind].y + falling[kind].y * fallSpeeds[i & 63]) * frames;
        drops[i].position.z += (noise[which].z * turbulence[kind].z + falling[kind].z) * frames;
        int moved = 0;
        drops[i].position.y -= step.y;
        if (drops[i].position.y < -half)
            drops[i].position.y += boxSize;
        else if (drops[i].position.y >= half)
            drops[i].position.y -= boxSize;
        drops[i].position.x -= step.x;
        drops[i].position.z -= step.z;
        if (drops[i].position.x < -half) {
            drops[i].position.x += boxSize;
            moved = 1;
        } else if (drops[i].position.x >= half) {
            drops[i].position.x -= boxSize;
            moved = 1;
        }
        if (drops[i].position.z < -half) {
            drops[i].position.z += boxSize;
            moved = 1;
        } else if (drops[i].position.z >= half) {
            drops[i].position.z -= boxSize;
            moved = 1;
        }
        if (moved) {
            top = drops[i].position;
            top.y += 5000.0f;
            bottom = drops[i].position;
            bottom.y -= 5000.0f;
            top += dropOffset;
            bottom += dropOffset;
            ray.Init(top, bottom);
            water.Init(top, bottom, 15);
            if (scene.Collide(ray, filter)) {
                VIVect3 hit = ray.GetHitPoint();
                drops[i].onWater = 0;
                if (scene.Collide(water)) {
                    VIVect3 surface = water.GetHitPoint();
                    if (surface.y > hit.y) {
                        hit = surface;
                        drops[i].onWater = 1;
                    }
                }
                drops[i].floor = hit.y;
                drops[i].position.y = hit.y - dropOffset.y;
                drops[i].position.y = boxSize * 0.5f + (drops[i].position.y - boxSize * 0.5f) * RANDOM();
            }
        }
        if (drops[i].position.y + dropOffset.y < drops[i].floor) {
            if (kind == 0 && i < count) {
                VIVect3 at;
                at.x = drops[i].position.x + dropOffset.x;
                at.y = drops[i].floor + 0.08f;
                at.z = drops[i].position.z + dropOffset.z;
                AddSplash(at);
            }
            if (drops[i].onWater == 1) {
                drops[i].position.x = RANDOM() * boxSize - boxSize * 0.5f;
                drops[i].position.z = RANDOM() * boxSize - boxSize * 0.5f;
            }
            drops[i].position.y = GREATER(half, drops[i].floor - dropOffset.y);
        }
        phases += 29;
    }
}
