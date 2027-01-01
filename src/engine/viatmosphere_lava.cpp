// VIAtmosphere::ProcessLavastorm: fireballs that fall round the camera.
#include "vicamera.h"
#include "viscene.h"
#include "viatmosphere.h"
#include "viwalkcollide.h"

static inline double Abs(double x) { return x < 0.0 ? -x : x; }

#define RANDOM() (((rand() * 131) & 0xFF) * (1.0f / 255.0f))
#define RANDOM_SIGNED() (((float)rand() - (float)rand()) * (1.0f / 2147483648.0f))

void VIAtmosphere::ProcessLavastorm(VIScene &scene, VICamera &camera)
{
    if (fireballCount < (int)(lavastormIntensity * 32.0f)) {
        VIVect3 start;
        VIVect3 end;
        start.x = RANDOM_SIGNED() * 50.0f;
        start.y = 5000.0f;
        start.z = RANDOM_SIGNED() * 50.0f;
        if (Abs(start.x) < 10.0 && Abs(start.z) < 10.0) {
            start.x += start.x < 0.0f ? -30.0f : 30.0f;
            start.z += start.z < 0.0f ? -30.0f : 30.0f;
        }
        start += camera.location;
        end = start;
        end.y -= 10000.0f;

        VICollRay ray;
        WeatherFilter filter;
        VIEnvRay water;
        ray.Init(start, end);
        water.Init(start, end, 15);
        if (scene.Collide(ray, filter)) {
            VIVect3 hit = ray.GetHitPoint();
            if (scene.Collide(water)) {
                VIVect3 surface = water.GetHitPoint();
                if (surface.y > hit.y)
                    hit = surface;
            }
            FIREBALL *fireball = (FIREBALL *)freeFireballs.RemHead();
            if (fireball) {
                fireballs.AddTail(fireball);
                fireballCount++;
                fireball->to = hit;
                fireball->from = hit;
                fireball->progress = 0.0f;
                fireball->from.y += 40.0f;
                fireball->speed = (RANDOM() * 0.6f + 0.7f) * 2.5f;
                fireball->landed = 0;
                fireball->fire.Create(particles, particles->ParticleDefinition(fireDefinition));
                fireball->fire.SetLocation(fireball->from);
                fireball->fire.SetLocation(fireball->from);
                fireball->smoke.Create(particles, particles->ParticleDefinition(smokeDefinition));
                fireball->smoke.SetLocation(fireball->to);
                fireball->smoke.SetLocation(fireball->to);
            }
        }
    }

    FIREBALL *next;
    for (FIREBALL *fireball = (FIREBALL *)fireballs.head; fireball->next; fireball = next) {
        next = (FIREBALL *)fireball->next;
        fireball->fire.ParticleCount();
        fireball->progress += particles->DeltaTime() * 0.15f * fireball->speed;
        if (fireball->progress >= 1.0f) {
            if (!fireball->landed) {
                fireball->landed = 1;
                fireball->smoke.Update();
            } else if (!fireball->smoke.ParticleCount()) {
                fireball->fire.Destroy();
                fireball->smoke.Destroy();
                fireball->Remove();
                freeFireballs.AddTail(fireball);
                fireballCount--;
            }
        } else {
            VIVect3 at = fireball->to - fireball->from;
            at *= fireball->progress;
            at += fireball->from;
            fireball->fire.SetLocation(at);
            fireball->fire.Update();
        }
    }
}
