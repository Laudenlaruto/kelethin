// Cat (main/Cat).
#include "cat.h"

Cat::Cat(Point3 pos, short h, char **tags) : Creature(pos, h, catResourceMap, 1000.0f, tags)
{
    moveSpeed = 20.0f;
    radius = 10.0f;
    createdFrame = frameNm;
    turnSpeed = 0.5f;
    damageTaken = 0;
    active = 0;
    setParameters(5.0f, 5.0f, 5.0f, 5.0f, 5.0f, 1);
    skin = eRand() % 9;
    f3C8 = 0;
    f3CC = 0;
    speedScale = (float)(int)eRand() * 0.0000152587890625f * 0.5f + 1.5f;
    running = findTagInt("type", 0);
    animInitState(&animation);
    if (running == 0) {
        state = 0;
        animAdd(&animation, (AnimationHeader *)resources[14].anim, 1);
    } else {
        state = 0xD;
        animAdd(&animation, (AnimationHeader *)resources[16].anim, 1);
    }
    objectAddToSlowRunList(this);
}

void Cat::msg_draw()
{
    heading -= leanInt;
    draw((_modelHeader *)resources[1].anim, (_texture *)resources[skin + 2].anim, 0);
    heading += leanInt;
}

int Cat::readyToSwitch()
{
    return animation.count == 1;
}

void Cat::addTurnAnimation()
{
    float t = turnVel * (1.0f / 512.0f);
    if (t > 1.0f)
        t = 1.0f;
    if (t < -1.0f)
        t = -1.0f;
    leanVel += (t - lean) * 0.09f;
    lean += leanVel;
    leanVel -= leanVel * 0.6f;
    t = lean * 0.90909094f;
    leanInt = (int)(t * 2177.0f);
    if (t > 0.0f) {
        animation.slots[2].weightIn = t;
        animation.slots[3].weightIn = 0.0f;
    } else {
        animation.slots[3].weightIn = -t;
        animation.slots[2].weightIn = 0.0f;
    }
}


void Cat::subTurnAnimation()
{
    float v = (-0.033333332f);
    animation.slots[2].weightInStep = v;
    animation.slots[3].weightInStep = v;
}

void Cat::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    creatureAdvanceAnimation(1.0f);
    slideBack(1.0f);
    if (state != 3 && state != 1 && state != 7)
        subTurnAnimation();
    else
        addTurnAnimation();
    switch (state) {
    case 2:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
        break;
    case 0:
        if (f3C8 < stunStart && readyToSwitch()) {
            if ((unsigned short)(eRand() & 1) == 0) {
                switchToWalk();
                setState(1);
            } else {
                switchToRun();
                setState(3);
            }
        } else if (f3CC < stunStart) {
            if (!(animation.status & 0x20)) {
                f3CC = stunStart + eRand() % 0x12C + 0x78;
                animAddOneShot(&animation, (AnimationHeader *)resources[15].anim, 0.01f, 0.01f, 0x20);
            }
        }
        break;
    case 13:
        if (f3C8 < stunStart && running == 0 && readyToSwitch() && !(animation.status & 8)) {
            if ((unsigned short)(eRand() & 1) == 0) {
                switchToWalk();
                setState(1);
            } else {
                switchToRun();
                setState(3);
            }
        } else if (f3CC < stunStart) {
            if (!(animation.status & 0x20)) {
                f3CC = stunStart + eRand() % 0x1E0 + 0xF0;
                if ((unsigned short)(eRand() & 1) == 0)
                    animAddOneShot(&animation, (AnimationHeader *)resources[17].anim, 0.2f, 0.3f, 0x20);
                else
                    animAddOneShot(&animation, (AnimationHeader *)resources[18].anim, 0.2f, 0.3f, 0x20);
            }
        }
        break;
    case 1:
        if (f3C8 < stunStart) {
            if ((unsigned short)(eRand() & 1))
                setState(0);
            else
                setState(0xD);
        } else {
            smartWander();
        }
        break;
    case 3:
        if (f3C8 < stunStart) {
            if ((unsigned short)(eRand() & 1))
                setState(0);
            else
                setState(0xD);
        } else {
            smartWander();
        }
        break;
    }
}


void Cat::setState(int newState)
{
    switch (newState) {
    case 0:
        f3C8 = stunStart + eRand() % 0x78 + 0x3C;
        f3CC = stunStart + eRand() % 0x3C + 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.5f, 3);
        break;
    case 13:
        f3C8 = stunStart + eRand() % 0x708 + 0x4B0;
        f3CC = stunStart + eRand() % 0x1E0 + 0xF0;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.3f, 3);
        break;
    case 1: {
        resetRouting();
        getSmartRandomDestination(0x12C);
        f3C8 = stunStart + eRand() % 0x12C + 0xB4;
        moveSpeed = 20.0f;
        if (animation.slots[1].weightIn < 0.0f)
            animation.slots[1].weightIn = 0.0f;
        animation.slots[1].weightInStep = 0.33333335f;
        break;
    }
    case 3: {
        resetRouting();
        getSmartRandomDestination(0x12C);
        f3C8 = stunStart + eRand() % 0x12C + 0xB4;
        moveSpeed = 40.0f;
        if (animation.slots[1].weightIn < 0.0f)
            animation.slots[1].weightIn = 0.0f;
        animation.slots[1].weightInStep = 0.33333335f;
        break;
    }
    case 6:
        newState = 3;
        break;
    case 8:
        newState = state;
        break;
    }
    state = newState;
}

void Cat::switchToWalk()
{
    animResetFramestates(&animation);
    animComponent kept = animation.slots[0];
    animation.count = 0;
    animAddHairy(&animation, (AnimationHeader *)resources[14].anim, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0x201);
    animAddHairy(&animation, (AnimationHeader *)resources[19].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
    animAddHairy(&animation, (AnimationHeader *)resources[20].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
    animAddHairy(&animation, (AnimationHeader *)resources[21].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
    animation.slots[4] = kept;
    animation.slots[4].weightOut = 1.0f;
    animation.slots[4].weightIn = 1.0f;
    animation.slots[4].weightInStep = (-0.033333332f);
    animation.count = 5;
}

void Cat::switchToRun()
{
    animResetFramestates(&animation);
    animComponent kept = animation.slots[0];
    animation.count = 0;
    animAddHairy(&animation, (AnimationHeader *)resources[14].anim, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0x201);
    animAddHairy(&animation, (AnimationHeader *)resources[11].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
    animAddHairy(&animation, (AnimationHeader *)resources[12].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
    animAddHairy(&animation, (AnimationHeader *)resources[13].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
    animation.slots[4] = kept;
    animation.slots[4].weightOut = 1.0f;
    animation.slots[4].weightIn = 1.0f;
    animation.slots[4].weightInStep = (-0.033333332f);
    animation.count = 5;
}

void Cat::msg_collision(GameObject *other)
{
    if (running != 1 && (state == 0 || state == 0xD) && readyToSwitch()) {
        switchToRun();
        setState(3);
    }
}
