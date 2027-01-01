// The start-up code of the unit that begins with fxResourceMap: its particles.
#include "particle.h"

// What it loads.
char *fxResourceMap[] = {
    "fx.lmp",
    0,
    "blood.vif",
    0,
    "blood.tex",
    0,
    "blood_yellow.vif",
    0,
    "blood_yellow.tex",
    0,
    "bloodpool.anm",
    0,
    "bloodsplat1.vif",
    0,
    "bloodsplat1.tex",
    0,
    "bloodsplat2.vif",
    0,
    "bloodsplat2.tex",
    0,
    "gutchunks.vif",
    0,
    "gutchunks.tex",
    0,
    "gutchunks_yellow.tex",
    0,
    0,
    0,
};

ParticleDef fxDust(92, 90, 64, 34, 92, 85, 64, 0, 20.68f, 9.55f, -5.03f, 2, 0, 2, 0);
ParticleDef particleBloodDrop(48, 6, 9, 204, 30, 6, 6, 0, 10.5f, 1.2f, -4.65f, 3, 0, 6, 0);
ParticleDef particleEctoDrop(80, 70, 5, 204, 60, 40, 5, 0, 10.5f, 1.2f, -4.65f, 3, 0, 6, 0);
ParticleDef particleSlimeDrop(39, 108, 40, 53, 40, 87, 19, 0, 10.5f, 1.2f, -4.65f, 3, 0, 6, 0);
ParticleDef snowParticle2(100, 210, 238, 90, 4, 63, 105, 0, 5.62f, 5.75f, -2.0f, 1, 1, 4, 0);
ParticleDef hitParticleBlood(48, 6, 9, 204, 30, 6, 6, 0, 4.5f, 1.2f, -2.65f, 1, 0, 6, 0);
ParticleDef hitParticleBigBlood(48, 6, 9, 204, 30, 6, 6, 0, 4.5f, 1.2f, -2.65f, 3, 0, 6, 0);
ParticleDef BurningHandsParticle1(213, 211, 49, 90, 438, 63, 4, 0, 11.624f, 93.42f, 0.0f, 1, 1, 4, 0);
ParticleDef LineParticle1(225, 169, 125, 118, 163, 131, 102, 19, 3.953f, 76.334f, 0.0f, 1, 2, 5, 0);
ParticleDef coneOfColdParticle1(100, 210, 238, 90, 4, 63, 105, 0, 11.62f, 51.75f, 0.0f, 1, 1, 4, 0);
extern ParticleDef snowParticle1 asm("snowParticle1_007D5F70");
ParticleDef snowParticle1(100, 210, 238, 90, 4, 63, 105, 0, 5.62f, 5.75f, -2.0f, 3, 1, 4, 0);
extern ParticleDef fireParticle asm("fireParticle_007D5FC0");
ParticleDef fireParticle(238, 210, 100, 180, 105, 63, 4, 0, 30.0f, 5.0f, 0.95f, 2, 1, 0, 0);
extern ParticleDef ballParticle asm("ballParticle_007D6010");
ParticleDef ballParticle(261, 290, 64, 257, 267, 20, 25, 0, 66.0f, 140.0f, 0.0f, 1, 1, 2, 0);
extern ParticleDef trailParticle asm("trailParticle_007D6060");
ParticleDef trailParticle(248, 283, -21, 128, 251, 144, 11, 32, 58.0f, 37.0f, 0.0f, 1, 1, 6, 0);
ParticleDef disintoParticle(261, 290, 64, 257, 267, 20, 25, 0, 9.6f, 8.6f, 0.0f, 2, 1, 8, 0);
ParticleDef blueDisintoParticle(64, 261, 290, 257, 25, 20, 267, 0, 9.6f, 8.6f, 0.0f, 2, 1, 8, 0);
ParticleDef crispyCritterParticle(20, 20, 20, 100, 15, 15, 15, 0, 8.0f, 5.6f, 0.0f, 2, 0, 9, 0);
ParticleDef cFireParticle(201, 191, 103, 70, 129, 20, 74, 0, 24.0f, 10.0f, 5.45f, 1, 1, 8, 0);
ParticleDef cSmokeParticle(64, 39, 15, 82, 0, 0, 0, 0, 15.0f, 63.0f, 1.5f, 3, 0, 6, 0);
ParticleDef glowParticle(100, 72, 40, 41, 145, 89, 25, 0, 24.5f, 8.75f, 0.0f, 1, 1, 4, 0);
ParticleDef shimmerElementalParticle(2, 83, 74, 224, 31, 43, 31, 214, 23.17f, 23.714f, 0.0f, 3, 3, 2, 0);
ParticleDef fireElementalBurstParticle(220, 62, 30, 41, 250, 79, 15, 0, 30.5f, 24.75f, 0.0f, 1, 1, 4, 0);
extern ParticleDef ballSparkParticle asm("ballSparkParticle_007D6330");
ParticleDef ballSparkParticle(333, 358, 287, 128, 122, 106, 349, 0, 5.94f, 8.57f, -9.32f, 1, 2, 0, 0);
extern ParticleDef ballSmokeParticle asm("ballSmokeParticle_007D6380");
ParticleDef ballSmokeParticle(111, 112, 154, 80, 33, 30, 28, 0, 8.0f, 75.0f, 0.1f, 2, 0, 6, 0);
ParticleDef lightningSwordParticle(111, 112, 154, 60, 33, 30, 28, -30, 15.0f, 30.0f, 0.1f, 0, 0, 6, 0);
ParticleDef flameSwordParticle(231, 87, 100, 29, 264, 63, 4, 0, 21.09f, 19.35f, 1.19f, 0, 1, 0, 0);
ParticleDef newFlameSwordParticle1(295, 195, 111, 413, 226, 11, 14, -11, 4.0f, 3.0f, -6.0f, 1, 1, 0, 0);
ParticleDef newFlameSwordParticle2(130, 116, 76, 87, 194, 120, 74, 0, 20.0f, 0.0f, 1.4f, 0, 1, 6, 0);
ParticleDef newFlameSwordParticle3(0, 0, 0, 64, 34, 30, 21, -32, 15.0f, 30.0f, 3.0f, 1, 0, 6, 0);
ParticleDef iceSwordParticle(100, 210, 238, 80, 4, 63, 105, -50, 12.0f, -12.0f, -7.0f, 0, 1, 8, 0);
ParticleDef newIceSwordParticle1(100, 210, 235, 140, 198, 199, 244, 140, 4.0f, 0.0f, -2.0f, 2, 1, 5, 0);
ParticleDef newIceSwordParticle2(100, 139, 255, 255, 198, 199, 244, 255, 7.0f, 0.0f, -8.3f, 2, 0, 5, 0);
ParticleDef particleWeaponBlood(48, 6, 9, 204, 30, 6, 6, 0, 10.5f, 1.2f, -4.65f, 1, 0, 6, 0);
ParticleDef particleWeaponEcto(80, 70, 5, 204, 60, 40, 5, 0, 10.5f, 1.2f, -4.65f, 1, 0, 6, 0);
ParticleDef particleWeaponSlime(39, 108, 40, 53, 40, 87, 19, 0, 10.5f, 1.2f, -4.65f, 1, 0, 6, 0);
ParticleDef flyingIcePuffParticle(68, 136, 144, 40, 137, 160, 158, 0, 20.0f, 250.0f, 2.0f, 2, 0, 6, 0);
ParticleDef iceHitParticle(111, 151, 154, 40, 60, 120, 127, 40, 10.0f, 10.0f, -5.0f, 2, 0, 6, 0);
ParticleDef vaporParticle(68, 136, 144, 40, 137, 160, 158, 0, 150.0f, 300.0f, 4.5f, 2, 0, 6, 0);
extern ParticleDef splashParticle asm("splashParticle_0042AE10");
ParticleDef splashParticle(121, 127, 126, 145, 66, 87, 68, 0, 5.5f, 5.26f, -25.54f, 2, 0, 2, 0);
extern ParticleDef sparkParticle asm("sparkParticle_007D6830");
ParticleDef sparkParticle(295, 195, 111, 149, 226, 11, 14, 24, 4.0f, 6.0f, -3.3f, 2, 1, 0, 0);
ParticleDef flameParticle(130, 116, 76, 87, 194, 120, 74, 0, 4.0f, 44.0f, 2.7f, 0, 1, 2, 0);
extern ParticleDef smokeParticle asm("smokeParticle_007D68D0");
ParticleDef smokeParticle(0, 0, 0, 64, 34, 30, 22, 0, 14.0f, 77.0f, 1.0f, 3, 0, 6, 0);
ParticleDef smokeParticleSmall(0, 0, 0, 64, 34, 30, 22, 0, 30.0f, 50.0f, 1.0f, 2, 0, 6, 0);
ParticleDef gasParticle(36, 89, 49, 56, 65, 144, 85, 0, 25.7f, 80.0f, 0.0f, 2, 1, 6, 0);
extern ParticleDef hitParticleDust2 asm("hitParticleDust2_007D69C0");
ParticleDef hitParticleDust2(92, 89, 64, 20, 92, 85, 64, 0, 60.68f, 120.55f, -3.03f, 2, 0, 2, 0);
ParticleDef froststormParticle1(100, 210, 235, 140, 198, 199, 244, 140, 4.0f, 0.0f, -7.0f, 3, 1, 5, 0);
ParticleDef froststormParticle2(100, 139, 255, 255, 198, 199, 244, 0, 8.0f, 6.0f, -8.3f, 3, 0, 5, 0);
ParticleDef froststormParticle3(144, 148, 173, 298, 120, 117, 114, 4, 8.3f, 8.2f, -1.3f, 2, 1, 8, 0);
ParticleDef froststormParticle4(117, 137, 215, 121, 148, 147, 223, 5, 6.0f, 20.0f, 0.0f, 3, 1, 6, 0);
ParticleDef rainoffireCloud(15, 10, 10, 14, 0, 0, 0, 0, 70.4f, 50.3f, 0.0f, 1, 0, 6, 0);
ParticleDef rainoffireDrops(237, 50, 10, 40, 217, 50, 10, 125, 26.5f, 5.0f, -20.0f, 1, 2, 5, 0);
ParticleDef rainoffireSplashParticle(117, 137, 215, 121, 148, 147, 223, 0, 3.361f, 38.9f, -0.352f, 3, 2, 7, 0);
