// VIParticleEmitter::Update: the particles that are new in this frame.
#define VIMATRIX44_CTOR
#define VIVECT3_COPY
#include "../ptrint.h"
#include "viparticlesystem.h"

extern "C" int rand();

// between -1 and 1
static inline float RandomSigned()
{
    return ((float)rand() - (float)rand()) * (1.0f / 2147483648.0f);
}

int VIParticleEmitter::Update()
{
    if (!system || !definition)
        return -1;
    BlendMotifs();
    float seconds = system->delta;
    float amount = (attributes.birthrate + RandomSigned() * attributes.birthrateVar) * seconds;
    float frames = 1.0f / seconds;
    if (attributes.deltaSpawn != 0.0f)
        amount += location.Distance(lastLocation) * attributes.deltaSpawn;
    amount += rest;
    int i;
    int number = (int)amount;
    rest = amount - number;
    float share = 1.0f / number;
    VIVect3 at = lastLocation;
    VIVect3 step = location - at;
    step *= share;
    VIMatrix44 rotation;
    VIVect3 offset;
    VIVect3 velocity;
    VIVect3 oldOffset;
    VIVect3 oldVelocity;
    int firstFrame;
    int frameCount;
    switch (definition->TextureConfiguration()) {
    case 1:
        firstFrame = 0;
        frameCount = 1;
        break;
    case 2:
        firstFrame = 5;
        frameCount = 2;
        break;
    case 3:
        firstFrame = 1;
        frameCount = 3;
        break;
    case 4:
        firstFrame = 1;
        frameCount = 4;
        break;
    }
    for (i = 0; i < number; i++) {
        VIParticle *particle = (VIParticle *)system->unused.RemHead();
        if (!particle)
            break;
        if (attributes.pattern) {
            particle->position = attributes.pattern[rand() % attributes.patternSize];
            particle->position = particle->position * direction;
            particle->position += at;
        } else {
            particle->position = at;
        }
        at += step;
        particles.AddTail(particle);
        particleCount++;
        particle->age = 0.0f;
        float lives = attributes.lifespan + RandomSigned() * attributes.lifespanVar;
        particle->ageRate = lives;
        if (lives >= 0.0f)
            lives = LESSER(lives, 1000.0f);
        else
            lives = 0.0f;
        particle->ageRate = 1.0f / lives;
        particle->drag = attributes.friction;
        particle->gravity = attributes.gravity;
        if (firstFrame)
            particle->frame = firstFrame + rand() % frameCount;
        else
            particle->frame = 0;
        particle->colorRate = attributes.gradientRepeat;
        particle->size = (attributes.startSize + RandomSigned() * attributes.startSizeVar) * 0.5f;
        particle->growth = ((attributes.endSize + RandomSigned() * attributes.endSizeVar) * 0.5f - particle->size) * particle->ageRate;
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        velocity = attributes.nozzleAxis;
        if (attributes.nozzleHprVarSet) {
            oldVelocity = velocity;
            rotation.RotateHPR(VIVect3(attributes.nozzleHprVar.x * RandomSigned(), attributes.nozzleHprVar.y * RandomSigned(), attributes.nozzleHprVar.z * RandomSigned()));
            rotation.Mul(oldVelocity, velocity);
        }
        if (attributes.outerHprVarSet | attributes.outerOffsetSet) {
            oldOffset = offset;
            oldOffset += attributes.outerOffset;
            oldVelocity = velocity;
            rotation.RotateHPR(VIVect3(attributes.outerHprVar.x * RandomSigned(), attributes.outerHprVar.y * RandomSigned(), attributes.outerHprVar.z * RandomSigned()));
            rotation.Mul(oldOffset, offset);
            rotation.Mul(oldVelocity, velocity);
        }
        if (attributes.innerHprVarSet | attributes.innerOffsetSet) {
            oldOffset = offset;
            oldOffset += attributes.innerOffset;
            oldVelocity = velocity;
            rotation.RotateHPR(VIVect3(attributes.innerHprVar.x * RandomSigned(), attributes.innerHprVar.y * RandomSigned(), attributes.innerHprVar.z * RandomSigned()));
            rotation.Mul(oldOffset, offset);
            rotation.Mul(oldVelocity, velocity);
        }
        velocity = velocity * direction;
        offset = offset * direction;
        particle->position += offset;
        velocity *= (attributes.velocity + RandomSigned() * attributes.velocityVar);
        particle->velocity = velocity;
        if (attributes.inheritVelocity != 0.0f) {
            oldVelocity = location;
            oldVelocity -= lastLocation;
            oldVelocity *= frames;
            oldVelocity *= attributes.inheritVelocity;
            particle->velocity += oldVelocity;
        }
    }
    return 0;
}
