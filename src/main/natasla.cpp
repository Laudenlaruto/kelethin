// Natasla (main/Natasla).
#include "monsters.h"

extern GameObject::resourceMap nataslaResourceMap[];
void objectAddToSlowRunList(GameObject *o);

Natasla::Natasla(Point3 pos, short heading, char **tags) : Creature(pos, heading, nataslaResourceMap, 10.0f, tags)
{
    turnSpeed = 1.2f;
    radius = 15.0f;
    createdFrame = frameNm;
    flags |= 0x1000008;
    flags64 |= 0x200040000LL;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    f100 = 0;
    for (int i = 4; i >= 0; i--)
        resist[i] = 1.0f;
    speedScale = 1.0f;
    setParameters(1.4f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
    hitPoints = 1000.0f;
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[3].anim, 1);
    objectAddToSlowRunList(this);
    finishConstruction();
}

void matIdent(Matrix34 *m);
void matRot(Matrix34 *m, int axis, short ang);
void matTrans(Matrix34 *a, float x, float y, float z);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir, float scale);

// Draws it, and the five parts that hang off it at their attachment points, each spinning at its own rate on its own axis.
void Natasla::msg_draw()
{
    Point3 held;
    Point3 dir;
    Matrix34 m;
    draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &held, &dir, 1.0f);
    matIdent(&m);
    matTrans(&m, held.x, held.y, held.z);
    matRot(&m, 2, *(unsigned short *)&stunStart << 7);
    modelDraw((_modelHeader *)resources[4].anim, (_texture *)resources[5].anim, 1, held, &m, 0, -1, 0, 0);
    modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 1, &held, &dir, 1.0f);
    matIdent(&m);
    matTrans(&m, held.x, held.y, held.z);
    matRot(&m, 1, *(unsigned short *)&stunStart << 12);
    modelDraw((_modelHeader *)resources[6].anim, (_texture *)resources[7].anim, 1, held, &m, 0, -1, 0, 0);
    modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 2, &held, &dir, 1.0f);
    matIdent(&m);
    matTrans(&m, held.x, held.y, held.z);
    matRot(&m, 0, *(unsigned short *)&stunStart << 8);
    modelDraw((_modelHeader *)resources[8].anim, (_texture *)resources[9].anim, 1, held, &m, 0, -1, 0, 0);
    modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 3, &held, &dir, 1.0f);
    matIdent(&m);
    matTrans(&m, held.x, held.y, held.z);
    matRot(&m, 2, *(unsigned short *)&stunStart << 10);
    modelDraw((_modelHeader *)resources[10].anim, (_texture *)resources[11].anim, 1, held, &m, 0, -1, 0, 0);
    modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 4, &held, &dir, 1.0f);
    matIdent(&m);
    matTrans(&m, held.x, held.y, held.z);
    matRot(&m, 2, -*(unsigned short *)&stunStart << 9);
    modelDraw((_modelHeader *)resources[12].anim, (_texture *)resources[13].anim, 1, held, &m, 0, -1, 0, 0);
}

void Natasla::setState(int newState)
{
    switch (newState) {
    case 0:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.3f, 3);
        break;
    case 1:
    case 3:
    case 5:
    case 6:
    case 8:
    case 9:
    case 10:
        newState = state;
        break;
    }
    state = newState;
}

void Natasla::msg_run()
{
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    creatureAdvanceAnimation(1.0f);
}
