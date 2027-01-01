// The start-up code of the unit that begins with nmPlayers: the players and the particles.
#include "net.h"
#include "particle.h"

int nmPlayers = 1;
Point3 playerV, lightPos;
PlayerGold player[4];

extern ParticleDef trailParticleSpark asm("trailParticleSpark_007CB550");
ParticleDef trailParticleSpark(200, 200, 150, 300, 200, 175, 100, 0, 2.0f, 5.0f, -20.0f, 1, 2, 2, 0);
ParticleDef blueSpark(57, 59, 100, 154, 56, 43, 100, -74, 48.432f, 9.295f, -3.561f, 1, 1, 48, 0);
ParticleDef redSpark(100, 57, 59, 154, 100, 56, 43, -74, 48.432f, 9.295f, -3.561f, 1, 1, 9, 0);
extern ParticleDef fuseParticle asm("fuseParticle_007CB640");
ParticleDef fuseParticle(255, 255, 255, 255, 0, 0, 0, 0, 8.0f, 3.0f, -5.0f, 1, 1, 0, 0);
extern ParticleDef smokeParticle asm("smokeParticle_007CB690");
ParticleDef smokeParticle(100, 44, 0, 23, -77, -54, 0, 0, 26.0f, 21.0f, -3.88f, 2, 0, 5, 0);
extern ParticleDef playerSlamParticle asm("slamParticle_007CB6E0");     // creature.h has the other slamParticle
ParticleDef playerSlamParticle(228, 150, 150, 150, 255, 0, 0, 0, -8.0f, 15.0f, -0.0f, 2, 2, 6, 0);
