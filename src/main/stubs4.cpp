// Empty virtual-method defaults and one-field accessors (8-byte functions).
#include "gameobject.h"
#include "gothtrap.h"
#include "generator.h"
#include "monsters.h"
#include "player.h"
#include "trap.h"

extern char playedStinger;

void RecallEffect::msg_run() {}
void RecallEffect::msg_draw() {}

void DummyDamager::msg_draw() {}

void FireEffect::msg_collision(GameObject *o) {}

void poisonGasSpell::msg_draw() {}

void FrostStormSpell::msg_draw() {}

void LavaMonster::loseBodyPart(int part) {}

void Badger::msg_moveCollision(GameObject **o) {}

int Critter::msg_load(char *buf) { return 0; }
int Critter::msg_save(char *buf) { return 0; }
void Critter::msg_hurt(float damage, GameObject *from, int kind) {}

void Generator::msg_draw() {}
_modelHeader *Generator::getModel() { return 0; }

void SeaMonster::msg_moveCollision(GameObject **o) {}

void FireFly::setState(int s) {}
void FireFly::msg_moveCollision(GameObject **o) {}

void beetleProjectile::msg_draw() {}

void DoorSwing::msg_presave() {}

void RollDoor::msg_presave() {}

void WeaponRack::msg_poke(int who) {}

void Weather::msg_run() {}

void Teleporter::msg_draw() {}
void Teleporter::setState(int s) {}
void Teleporter::setActiveChunks() {}

void LostSoul::msg_draw() {}

void Root::msg_draw() {}

void OniBall::msg_draw() {}

void UnholyAura::msg_draw() {}

void Trap::msg_draw() {}

void GothTrap::msg_run() {}

void NPC::specificSetup() { playedStinger = 0; }
void NPC::msg_hurt(float damage, GameObject *from, int kind) {}

void PhProp::setOnFire(int f) { burning = f; }

int SpellBash::canQueue() { return hit; }
int SpellShieldBash::canQueue() { return hit; }

void AnimatedMissile::msg_draw() {}
int AnimatedMissile::getCollisionEffect() { return 0; }

void Spell::draw() {}
int Spell::canQueue() { return 0; }

_modelHeader *Critter::getModel() { return model; }
_modelHeader *NPC::getModel() { return model; }

void Player::setActiveChunks() {}
void Player::stun(int t) {}
_modelHeader *Player::getModel() { return modelHeader; }

void Creature::setState(int s) { state = s; }
void Creature::root(int t) { stateTimer = t; }
int Creature::getSkillRank(int s) { return 0; }
_modelHeader *Creature::getModel() { return (_modelHeader *)resources[1].anim; }

unsigned int GameObject::eRand()
{
    seed = seed * 0x19660D + 0x3C6EF35F;
    return seed >> 16;
}

void GameObject::msg_hurt(float damage, GameObject *from, int kind) {}
void GameObject::msg_trigger(int v) {}
void GameObject::msg_run() {}
void GameObject::msg_draw() {}
void GameObject::msg_collision(GameObject *o) {}
void GameObject::msg_route(int v) {}
int GameObject::msg_load(char *buf) { return 0; }
int GameObject::msg_save(char *buf) { return 0; }
void GameObject::msg_moveCollision(GameObject **o) {}
int GameObject::msg_getPokeName(unsigned short *buf, int n) { return 0; }
void GameObject::msg_poke(int who) {}
_modelHeader *GameObject::getModel() { return 0; }
