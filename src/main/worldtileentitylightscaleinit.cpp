// The start-up code of the unit that begins with worldTileEntityLightScale: the slots the world hands out, and its particles.
#define WORLD_SLOTS
#include "creature.h"
#include "particle.h"
#include "world.h"

float worldTileEntityLightScale = 1.0f;

Point3 worldCameraPos;
Point3 worldViewCenter;
FrustumPlane worldFrustum[6];

ParticleEmitterSlot ParticleEmitterArray[16];

DynamicLight DynamicLightArray[16];

RouteQueue routeQueue[128];

Point3 shootGoalP;
Point3 viewFrustum[6];
FrustumPlane worldClipFrustum[6];
Point3 clipViewFrustum[6];
ParticleDef droplet(70, 70, 150, 50, 60, 60, 170, 230, 10.68f, 8.55f, -60.03f, 3, 2, 0, 0);
extern ParticleDef rainSplashParticle asm("rainSplashParticle_006EBAF0");
ParticleDef rainSplashParticle(50, 50, 100, 100, 170, 200, 250, 0, 1.0f, 10.0f, 0.0f, 1, 1, 7, 0);

WorldAnim worldAnimation[64];
ParticleDef ParticleEmitterTestParticle(130, 130, 130, 0, 100, 100, 100, 205, 5.0f, 5.0f, 1.0f, 3, 1, 4, 0);
