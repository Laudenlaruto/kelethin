// VIWalkControl: how something with legs moves through a scene.
#define VIVECT3_CROSS
#define VIHSPRITE_DEFAULTSCALE
#include "../ptrint.h"
#include "vicsprite.h"
#include "viscene.h"
#include "viwalkcontrol.h"

extern "C" {
float atan2f(float y, float x);
float fabsf(float number);
}

static inline void SetScaled(VIVect3 &v, const VIVect3 &w, float s) { v.x = w.x * s; v.y = w.y * s; v.z = w.z * s; }

VIWalkControl::VIWalkControl()
{
}

int VIWalkControl::SetLocation(const VIVect3 &place, const VIVect3 &turn, VIScene &scene)
{
    int turning = before.state & WALK_TURNING;
    before.time = scene.GetTime();
    before.location = place;
    before.speed.Set(0.0f, 0.0f, 0.0f);
    before.force.Set(0.0f, 0.0f, 0.0f);
    before.angles = turn;
    before.angles.y = 0.0f;
    before.angles.z = 0.0f;
    before.turnSpeed.Set(0.0f, 0.0f, 0.0f);
    before.turnForce.Set(0.0f, 0.0f, 0.0f);
    before.animation = WALKANIMATION_STAND;
    before.lift = 0.0f;
    before.floorHeight = place.y;
    before.targetHeading = before.angles.x;
    before.floorNormal.Set(0.0f, 1.0f, 0.0f);
    before.state = turning | WALK_ONFLOOR;
    now = before;
    InitIntermediate();
    return 0;
}

int VIWalkControl::Process(int check, VIScene &scene)
{
    int was = now.state;
    long left = scene.GetTime() - before.time;
    int limit = check ? longest : interval;
    while (left > 0) {
        long step;
        if (longest < left) {
            step = left - longest;
            now.time = before.time + step;
        } else {
            step = limit < left ? limit : left;
            now.time = before.time + step;
            float seconds = (int)step * 0.001f;
            UpdatePhysics(seconds);
            AutoPitch(seconds);
            Move(check, scene);
            UpdateDirections();
            UpdateLocomotion(seconds);
        }
        left -= step;
        before = now;
    }
    if (!check)
        ClearForces();
    flags = 0;
    if (!(was & WALK_ONFLOOR) && (now.state & WALK_ONFLOOR) && !(now.state & WALK_UNDER) && !(was & WALK_UNDER))
        flags = 16;
    return 0;
}

int VIWalkControl::Run(float x, float y)
{
    VIVect3 step;
    VIVect3 unused;
    if ((now.state & WALK_ONFLOOR) || (now.state & WALK_BLOCKED) || (now.state & WALK_UNDER) || (now.state & WALK_SURFACE)) {
        step.Set(LESSER(GREATER(x, -1.0f), 1.0f), LESSER(GREATER(y, -1.0f), 1.0f), 0.0f);
        if (step.Magnitude() > 1.0f)
            step.Normalize();
        if (x > runFrom) {
            if (!((now.state & WALK_UNDER) || (now.state & WALK_SURFACE))) {
                if (!(now.state & WALK_MUDFLOOR))
                    now.force.AddScaled(forward, runForce * step.x);
                else
                    now.force.AddScaled(forward, walkForce * step.x);
            } else {
                if (!((now.state & WALK_MUD) || (now.state & WALK_MUDSURFACE)))
                    now.force.AddScaled(look, runForce * step.x);
                else
                    now.force.AddScaled(look, walkForce * step.x);
            }
            now.force.AddScaled(side, runForce * step.y);
        } else {
            if (!((now.state & WALK_UNDER) || (now.state & WALK_SURFACE)))
                now.force.AddScaled(forward, walkForce * step.x);
            else
                now.force.AddScaled(look, walkForce * step.x);
            now.force.AddScaled(side, walkForce * step.y);
        }
    }
    return 0;
}

// As Move(), but the direction is seen from the camera.
int VIWalkControl::ViewRelativeMove(const VIVect3 &view, float x, float y)
{
    VIVect2 stick;
    VIVect3 ahead;
    VIVect3 up;
    VIVect3 across;
    VIVect3 way;
    if (now.state & WALK_CAMERATURNS)
        return Move(x, 0.0f);
    if ((now.state & WALK_ONFLOOR) || (now.state & WALK_BLOCKED) || (now.state & WALK_UNDER) || (now.state & WALK_SURFACE)) {
        float pitch;
        float roll;
        float heading;
        stick.Set(x, y);
        float size = stick.Magnitude();
        stick.Normalize();
        ahead = view;
        ahead[1] = 0.0f;
        ahead.Normalize();
        up.Set(0.0f, 1.0f, 0.0f);
        across.Cross(ahead, up);
        across.Normalize();
        if (size > walkFrom) {
            SetScaled(way, ahead, stick.x);
            way.AddScaled(across, stick.y);
            if (size > runFrom) {
                if (!((now.state & WALK_MUD) || (now.state & WALK_MUDSURFACE) || (now.state & WALK_MUDFLOOR)))
                    now.force.AddScaled(way, runForce);
                else
                    now.force.AddScaled(way, walkForce);
            } else {
                now.force.AddScaled(way, walkForce);
            }
            way.HPR(&heading, &pitch, &roll);
        } else {
            heading = now.targetHeading;
        }
        SetTargetHeading(heading);
    }
    return 0;
}

// As Walk(), but the direction is seen from the camera.
int VIWalkControl::ViewRelativeWalk(const VIVect3 &view, float x, float y)
{
    VIVect2 stick;
    VIVect3 ahead;
    VIVect3 up;
    VIVect3 across;
    VIVect3 way;
    if (now.state & WALK_CAMERATURNS)
        return Walk(x, 0.0f);
    if ((now.state & WALK_ONFLOOR) || (now.state & WALK_BLOCKED) || (now.state & WALK_UNDER) || (now.state & WALK_SURFACE)) {
        float pitch;
        float roll;
        float heading;
        stick.Set(x, y);
        float size = stick.Magnitude();
        stick.Normalize();
        ahead = view;
        ahead[1] = 0.0f;
        ahead.Normalize();
        up.Set(0.0f, 1.0f, 0.0f);
        across.Cross(ahead, up);
        across.Normalize();
        if (size > walkFrom) {
            SetScaled(way, ahead, stick.x);
            way.AddScaled(across, stick.y);
            now.force.AddScaled(way, walkForce);
            way.HPR(&heading, &pitch, &roll);
        } else {
            heading = now.targetHeading;
        }
        SetTargetHeading(heading);
    }
    return 0;
}

int VIWalkControl::SetUpdatePhysics(VIWalkPhysics &physics, VIScene &scene)
{
    VIVect3 from;
    VIVect3 floor;
    before = physics;
    before.time = scene.GetTime();
    now = before;
    InitIntermediate();
    if (before.state & WALK_ONFLOOR) {
        from = before.location;
        from[1] += height;
        if (CalcFloor(scene, from, floor) < 0)
            return -1;
        before.location = floor;
        now.location = before.location;
    }
    return 0;
}

int VIWalkControl::CalcPitchRollToLandscape(VIVect3 &turn) const
{
    VIVect3 up;
    VIVect3 ahead;
    VIVect3 across;
    if (before.state & WALK_SCENEFLOOR) {
        up = before.floorNormal;
        ahead.HPR(turn[0], 0.0f, 0.0f);
        across.Cross(up, ahead);
        across.Normalize();
        ahead.Cross(across, up);
        turn.y = -atan2f(ahead.y, sqrtf(1.0f - ahead.y * ahead.y));
        turn.z = atan2f(across.y, sqrtf(1.0f - across.y * across.y));
    } else {
        turn.z = turn.y = 0.0f;
    }
    return 0;
}

int VIWalkControl::UpdateLocomotion(float seconds)
{
    VIVect3 speed;
    speed = now.location - before.location;
    float aheadSpeed = speed.Dot(forward) / seconds;
    float sideSpeed = speed.Dot(side) / seconds;
    if (!((now.state & WALK_UNDER) || (now.state & WALK_SURFACE))) {
        if (now.state & WALK_ONFLOOR) {
            if (aheadSpeed > walkSpeed + (runSpeed - walkSpeed) * 0.1f)
                now.animation = WALKANIMATION_RUN;
            else if (sideSpeed > moves && fabsf(sideSpeed) > fabsf(aheadSpeed) && before.animation != WALKANIMATION_WALK && before.animation != WALKANIMATION_BACK)
                now.animation = WALKANIMATION_RIGHT;
            else if (sideSpeed < -moves && fabsf(sideSpeed) > fabsf(aheadSpeed) && before.animation != WALKANIMATION_WALK && before.animation != WALKANIMATION_BACK)
                now.animation = WALKANIMATION_LEFT;
            else if (sideSpeed > moves && fabsf(sideSpeed) > fabsf(aheadSpeed) * 1.5f)
                now.animation = WALKANIMATION_RIGHT;
            else if (sideSpeed < -moves && fabsf(sideSpeed) > fabsf(aheadSpeed) * 1.5f)
                now.animation = WALKANIMATION_LEFT;
            else if (aheadSpeed > moves)
                now.animation = WALKANIMATION_WALK;
            else if (aheadSpeed < -moves)
                now.animation = WALKANIMATION_BACK;
            else if (now.turnSpeed.x > turnSpeed * 0.5f)
                now.animation = WALKANIMATION_TURNLEFT;
            else if (now.turnSpeed.x < -(turnSpeed * 0.5f))
                now.animation = WALKANIMATION_TURNRIGHT;
            else
                now.animation = WALKANIMATION_STAND;
        } else {
            now.animation = WALKANIMATION_FALL;
        }
    } else {
        if (fabsf(now.turnSpeed[1]) > turnSpeed * 0.25f || fabsf(now.turnSpeed[0]) > turnSpeed * 0.25f || aheadSpeed > moves || fabsf(sideSpeed) > moves)
            now.animation = WALKANIMATION_SWIM;
        else
            now.animation = WALKANIMATION_FLOAT;
    }
    return 0;
}

int VIWalkControl::UpdateSprite(VICSprite &sprite, VIScene &scene)
{
    VIVect3 center(0.0f, height * sprite.GetDefaultScale(), 0.0f);
    VIVect3 turn;
    VIVect3 place;
    if (!(flags & 16))
        sprite.SetLocomotion((VICSpriteAnimID)before.animation, scene);
    else
        sprite.SetLocomotion((VICSpriteAnimID)7, scene);
    if ((now.state & WALK_UNDER) && !(now.state & WALK_SURFACE)) {
        turn.Set(0.0f, now.angles.y, 0.0f);
        place.Set(0.0f, 0.0f, 0.0f);
    } else {
        if (now.state & WALK_SURFACE)
            place.Set(0.0f, height - height * sprite.GetDefaultScale(), 0.0f);
        else
            place.Set(0.0f, 0.0f, 0.0f);
        turn.Set(0.0f, 0.0f, 0.0f);
    }
    sprite.BlendToCenterTransform(center, turn, 1.0f, place, 400, scene);
    return 0;
}
