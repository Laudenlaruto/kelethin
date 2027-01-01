// VIParticleSystem::Render: moves the particles of every emitter and draws them.
#include "viparticlesystem.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "vibillboard.h"

int VIParticleSystem::Init(long now, VIRaster *newRaster, int count)
{
    int i;

    particleCount = count;
    time = now;
    raster = newRaster;
    particles = new VIParticle[count];
    unused.Init();
    for (i = 0; i < particleCount; i++)
        unused.AddTail(&particles[i]);
    for (i = 0; i < 8; i++)
        deltas[i] = 1.0f / 30.0f;
    delta = 0.0f;
    return 0;
}

int VIParticleSystem::Render(long now, VIRaster &raster)
{
    float seconds = (int)(now - time) * 0.001f;
    float sum = 0.0f;
    int i;

    time = now;
    seconds = seconds < 0.1f ? seconds : 0.1f;
    for (i = 0; i < 7; i++)
        sum += deltas[i];
    sum += seconds;
    sum *= 0.125f;
    for (i = 6; i >= 0; i--)
        deltas[i + 1] = deltas[i];
    deltas[0] = seconds;
    delta = sum;

    for (VIParticleEmitter *emitter = (VIParticleEmitter *)emitters.head; emitter->next; emitter = (VIParticleEmitter *)emitter->next) {
        if (!emitter->particles.head->next)
            continue;
        raster.SetMaterial(emitter->definition->material);
        int left = emitter->particleCount;
        int count;
        VIVect3 step;
        VIColor32F color;
        VIBillboard *billboard = 0;
        emitter->dynamicBounds.min.Set(10000000.0f, 10000000.0f, 10000000.0f);
        emitter->dynamicBounds.max.Set(-10000000.0f, -10000000.0f, -10000000.0f);
        VIParticle *next;
        for (VIParticle *particle = (VIParticle *)emitter->particles.head; particle->next; particle = next) {
            next = (VIParticle *)particle->next;
            step = particle->velocity;
            step *= delta;
            particle->velocity *= 1.0f - particle->drag * delta;
            if (!billboard)
                count = raster.BeginBillboards(&billboard, left);
            emitter->space.Mul(particle->position, billboard->position);
            billboard->width = particle->size;
            billboard->height = particle->size;
            billboard->flags = particle->frame << 2;
            billboard->color = emitter->attributes.gradient[(int)(particle->age * 31.0f * particle->colorRate) & 31];
            particle->position += step;
            if (particle->position.x < emitter->dynamicBounds.min.x)
                emitter->dynamicBounds.min.x = particle->position.x;
            if (particle->position.y < emitter->dynamicBounds.min.y)
                emitter->dynamicBounds.min.y = particle->position.y;
            if (particle->position.z < emitter->dynamicBounds.min.z)
                emitter->dynamicBounds.min.z = particle->position.z;
            if (particle->position.x > emitter->dynamicBounds.max.x)
                emitter->dynamicBounds.max.x = particle->position.x;
            if (particle->position.y > emitter->dynamicBounds.max.y)
                emitter->dynamicBounds.max.y = particle->position.y;
            if (particle->position.z > emitter->dynamicBounds.max.z)
                emitter->dynamicBounds.max.z = particle->position.z;
            billboard++;
            left--;
            if (--count == 0) {
                raster.EndBillboards();
                billboard = 0;
            }
            if (emitter->hasAttractor) {
                step = emitter->attractor;
                step -= particle->position;
                step.Normalize();
                step *= emitter->attraction * delta;
                particle->velocity += step;
            }
            particle->velocity.y += particle->gravity * delta;
            particle->age += particle->ageRate * delta;
            particle->size += particle->growth * delta;
            if (particle->age >= 1.0f) {
                particle->Remove();
                emitter->particleCount--;
                unused.AddTail(particle);
            }
        }
        if (billboard) {
            raster.EndBillboards();
            billboard = 0;
        }
    }
    return 0;
}
