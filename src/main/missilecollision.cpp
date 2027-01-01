// MissileWeapon::msg_collision (main/Prop), on its own.
#include "gameobject.h"
#include "body.h"
#include "autoprop.h"
#include "monsters.h"
#include "vec.h"

#include "skill.h"
#include "playerclass.h"

int playerGetSkillRank(int player, int skill);
void matIdent(Matrix33 *m);
extern SkillDodge *skills[];    // skills[2] is the dodge skill

void matRot(Matrix33 *a, int axis, short angle);

// Something came into its way. What is no creature stops it (a barrel or the like is hit); a friend of its owner does not. The special arrows of a player
// stick in the monster (0) or hurt in their own way (1, 5, 6). Then the target may turn it aside, or is struck: result is 1 when a monster was hurt, 3 for a
// player and 2 when it only stops.
void MissileWeapon::msg_collision(GameObject *other)
{
    if (this->result)
        return;
    GameObject *owner = 0;
    if (this->owner.first)
        owner = (GameObject *)this->owner.first->object;
    if (other) {
        if (!(other->flags & 0x20)) {
            if (typeid(*other) == typeid(AutoContainer))
                other->msg_hurt(0.0f, 0, 0);
            this->result = 2;
            return;
        }
        if (owner && (owner->flags & 0x20) && !((Creature *)owner)->isEnemy(other))
            return;
    }
    if ((other->flags & 0x20) && owner && (owner->flags & 0x40)) {
        if (other->flags & 0x40)
            return;
        if (other->flags & 0x1000000)
            return;
        if (kind == 0) {
            listOnewayLink(&stuckIn, LINKS(other), other);
            shadowBall = findClosestShadowBall(other);
            if (shadowBall && typeid(*other) != typeid(Skeleton)) {
                _modelHeader *model = other->getModel();
                if (model) {
                    Creature *c = (Creature *)other;
                    Point3 at;
                    Matrix33 turn;
                    Matrix33 mine;
                    modelGetShadowPos(model, &c->animation, c->pos, c->heading, shadowBall, &at, 0, &turn, c->speedScale);
                    matTranspose(&turn, &turn);
                    matIdent(&mine);
                    matRot(&mine, 2, heading);
                    matMul((Matrix33 *)&stuckTurn, &mine, &turn);
                }
            } else {
                listDestroy(&stuckIn);
            }
            flags |= 1;
        }
        if (kind == 1) {
            hurtKinds = 0x20;
            skill = 10000;
        } else if (kind == 5) {
            hurtKinds = 0x400;
            skill = 10000;
        } else if (kind == 6) {
            hurtKinds = 0x80;
            skill = 10000;
        }
    }
    if (!other)
        return;
    Player *player = 0;
    int chance = 0;
    if (other->flags & 0x40) {
        player = (Player *)other;
        chance = (int)(((SkillDodge *)skills[2])->getDeflectionChance(playerGetSkillRank(player->slot, 2)) * 100.0f);
    } else if ((other->flags & 0x20) && ((Creature *)other)->fD8) {
        chance = skills[2]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
    }
    if ((int)((unsigned)syncRand() % 100 + 1) < chance) {
        if (other->flags & 0x40)
            player->playerBlockSparks(0);
        if (this->model && texture)
            new (blockAlloc(sizeof(PhProp))) PhProp(pos, this->model, texture, 1, 0x2A, 0, 1.0f);
        objectAddToDeleteList(this);
        return;
    }
    if (!other)
        return;
    if (other->flags & 0x20) {
        int result;
        if (owner)
            result = gameAttackResolver(other, owner, damageMin, damageMax, skill, fDC, fE0, hurtKinds, weapon, false);
        else
            result = gameAttackResolver(other, this, damageMin, damageMax, skill, fDC, fE0, hurtKinds, weapon, false);
        if (result == 1) {
            if (other->flags & 0x40)
                this->result = 3;
            else
                this->result = 1;
        } else {
            this->result = 2;
        }
    } else {
        if (typeid(*other) == typeid(PushPhysicsProp))
            this->result = 2;
    }
}
