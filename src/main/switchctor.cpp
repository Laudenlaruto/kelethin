// Switch's constructor (unit main/Container), on its own: WorldPart's constructor is inlined in it (see
// floorswitchctor.cpp).
#include "worldpartinline.h"

// Pulled by poking; a world part whose collision is lifted once thrown.
Switch::Switch(Point3 pos, char **tags) : WorldPart(pos, 0, tags)
{
    flags |= 0x100000;
}

// The particles of the unit.
#include "particle.h"
ParticleDef fireTrailParticle(231, 87, 100, 88, 264, 63, 4, 0, 30.4f, 4.96f, 0.93f, 2, 1, 0, 0);
ParticleDef trackfireTrailParticle(42, 87, 100, 88, -11, 171, 328, 0, 30.4f, 4.96f, 0.93f, 2, 1, 0, 0);
ParticleDef saveParticle(62, 80, 280, 108, 34, 87, 193, 0, 8.0f, 15.0f, 0.22f, 3, 1, 6, 0);
ParticleDef saveParticle2(78, 139, 136, 97, 103, 103, 206, 0, 8.4f, 24.0f, 3.5f, 2, 0, 9, 0);
ParticleDef rainParticle(20, 20, 40, 0, 20, 20, 40, 175, 4.838f, 0.0f, 0.0f, 1, 2, 4, 0);
extern ParticleDef rainSplashParticle asm("rainSplashParticle_007D7440");
ParticleDef rainSplashParticle(50, 50, 100, 100, 170, 200, 250, 0, 1.0f, 10.0f, 0.0f, 1, 1, 7, 0);
ParticleDef snowParticle(200, 200, 200, 0, 200, 200, 200, 80, 5.0f, 1.6f, 0.0f, 2, 1, 6, 0);
ParticleDef teleportParticle1(2, 83, 74, 224, 31, 43, 31, 214, 82.17f, 74.714f, 0.0f, 3, 3, 2, 0);
ParticleDef teleportParticle2(72, 51, 6, 25, 43, 36, 32, 5, 3.17f, 72.714f, 0.0f, 3, 0, 6, 0);
Point3 shite;        // its name in retail
extern ParticleDef sparkParticle asm("sparkParticle_007D74F0");
ParticleDef sparkParticle(255, 255, 255, 255, 0, 0, 0, 0, 26.0f, 10.0f, -15.0f, 2, 1, 0, 0);
extern ParticleDef trailParticle asm("trailParticle_007D7540");
ParticleDef trailParticle(255, 240, 119, 128, 0, 0, 0, -159, 35.334f, 1.59f, 0.0f, 1, 1, 8, 0);
ParticleDef fireSmokeParticle(72, 31, 19, 128, 0, 0, 0, 0, 29.976f, 57.332f, 0.0f, 1, 1, 8, 0);
extern ParticleDef heatParticle asm("heatParticle_007D75E0");
ParticleDef heatParticle(5, 128, 128, 402, 128, 128, 128, -68, 100.0f, 100.0f, 0.0f, 2, 3, 0, 0);
ParticleDef fireHitParticle(250, 126, 86, 255, 0, 0, 0, 0, 60.0f, 10.0f, -15.0f, 1, 1, 9, 0);
ParticleDef fireSmoke(90, 50, 40, 70, 2, 5, 5, 0, 43.0f, 100.0f, 2.0f, 1, 0, 6, 0);
ParticleDef iceBallParticle1(100, 210, 238, 90, 4, 63, 105, 0, 11.0f, 50.0f, 0.0f, 1, 1, 4, 0);
extern ParticleDef fuseParticle asm("fuseParticle_007D7720");
ParticleDef fuseParticle(255, 255, 255, 255, 0, 0, 0, 0, 8.0f, 3.0f, -5.0f, 2, 1, 0, 0);
extern ParticleDef smokeParticle asm("smokeParticle_007D7770");
ParticleDef smokeParticle(100, 44, 0, 23, -77, -54, 0, 0, 26.0f, 21.0f, -3.88f, 2, 0, 5, 0);
ParticleDef rootParticle(96, 210, 103, 85, 70, 242, 74, 0, 0.759f, 28.559f, 0.0f, 1, 1, 15, 0);
ParticleDef oniRedParticle(254, 30, 27, 128, 250, 35, 34, 0, 38.124f, 1.261f, 0.0f, 2, 1, 9, 0);
ParticleDef oniGreenParticle(30, 254, 27, 128, 35, 250, 34, 0, 20.124f, 1.261f, 0.0f, 2, 1, 9, 0);
ParticleDef oniBlueParticle(27, 30, 254, 128, 34, 35, 250, 0, 38.124f, 1.261f, 0.0f, 2, 1, 9, 0);
ParticleDef unholyAuraParticle(250, 100, 250, 103, 255, 103, 238, 32, 62.381f, 37.381f, 2.045f, 1, 2, 6, 0);
