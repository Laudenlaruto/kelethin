// VISpellEventDriver: the events of a spell that are going on.
#define VIMATRIX44_CTOR
#define VIVECT4_PROJECT
#define VISPELLACTIVEEVENT_INLINE
#define VICSPRITE_PROJECTILE
#include "../ptrint.h"
#include "vispelleffect.h"
#include "vicameraeffect.h"
#include "vilightning.h"
#include "vimaterial.h"
#include "viraster_class.h"

extern "C" int VIHashResourceID(const char *name);
extern "C" double sin(double angle);
extern "C" int rand();
extern "C" float sinf(float angle);

// Every matrix of this file is read by the number of its row: retail compares with the 3 of Row(transform, 3) in a switch.
static inline VIVect4 &Row(VIMatrix44 &m, int i) { return m.row[i]; }

VISpellActiveEvent::VISpellActiveEvent(VISpellEvent *e, VIScene *s)
{
    event = e;
    scene = s;
    emitter = 0;
    secondEmitter = 0;
    blender = 0;
    attractor = -1;
    actor = -1;
    secondActor = -1;
    f2C[0].Set(0.0f, 0.0f, 0.0f);
    f2C[1].Set(0.0f, 0.0f, 0.0f);
    f44[0].Set(0.0f, 0.0f, 0.0f);
    f44[1].Set(0.0f, 0.0f, 0.0f);
    f5C[0].Set(0.0f, 0.0f, 0.0f);
    f5C[1].Set(0.0f, 0.0f, 0.0f);
}

static inline void CopyRotation(VIMatrix33 &to, const VIMatrix44 &from)
{
    to.row[0][0] = from.row[0][0];
    to.row[0][1] = from.row[0][1];
    to.row[0][2] = from.row[0][2];
    to.row[1][0] = from.row[1][0];
    to.row[1][1] = from.row[1][1];
    to.row[1][2] = from.row[1][2];
    to.row[2][0] = from.row[2][0];
    to.row[2][1] = from.row[2][1];
    to.row[2][2] = from.row[2][2];
}

int VISpellEventDriver::ProcessCreateSprite(VISpellActiveEvent *active, bool first)
{
    VISpellEvent *event = active->event;
    if (target != -1 && first == true) {
        ptrint actor = event->flags & 0x10000 ? effect->caster : target;
        if (event->flags & 0x20000)
            actor = effect->target;
        if (actor != -1) {
            VICSprite *sprite = (VICSprite *)scene->GetActorSpritePtr(actor);
            if (sprite) {
                VIMatrix44 transform;
                VIVect3 hpr;
                if (sprite->type != VISPRITE_CSPRITE || (event->flags & 0xFFFF) == 0xFFFF)
                    scene->GetActorTransform(actor, transform);
                else
                    sprite->CalcSlotWorldTransform((VICSpriteNodeID)(event->flags & 0xFFFF), actor, *scene, transform);
                transform.ConvertToEulerZXY(hpr);
                scene->SetActorLocation(active->actor, VIVect3(Row(transform, 3).x, Row(transform, 3).y, Row(transform, 3).z));
                scene->SetActorHPR(active->actor, hpr);
            }
        }
    }
    if (first == true && event->f10 && (int)(scene->GetTime() - active->startTime) > event->f10) {
        active->Remove();
        delete active;
    }
    return 0;
}

int VISpellEventDriver::ProcessCreateSound(VISpellActiveEvent *active, bool first)
{
    VISpellEvent *event = active->event;
    if (target != -1 && first == true) {
        ptrint actor = event->flags & 0x10000 ? effect->caster : target;
        if (event->flags & 0x20000)
            actor = effect->target;
        if (actor != -1) {
            VICSprite *sprite = (VICSprite *)scene->GetActorSpritePtr(actor);
            if (sprite) {
                VIMatrix44 transform;
                VIMatrix33 rotation;
                if (sprite->type != VISPRITE_CSPRITE || (event->flags & 0xFFFF) == 0xFFFF)
                    scene->GetActorTransform(actor, transform);
                else
                    sprite->CalcSlotWorldTransform((VICSpriteNodeID)(event->flags & 0xFFFF), actor, *scene, transform);
                CopyRotation(rotation, transform);
                scene->SetActorLocation(active->actor, VIVect3(Row(transform, 3).x, Row(transform, 3).y, Row(transform, 3).z));
            }
        }
    }
    if (first == true && event->f10 && (int)(scene->GetTime() - active->startTime) > event->f10) {
        active->Remove();
        delete active;
    }
    return 0;
}

#define VI_2PI 6.2831853f

int VISpellEventDriver::ProcessCreateEmitter(VISpellActiveEvent *active, bool first)
{
    VIVect3 position;
    VIVect3 turned;
    VIMatrix44 spin;
    VISpellEvent *event = active->event;
    if (target != -1) {
        ptrint actor;
        VICSprite *sprite;
        if (first == true) {
            actor = event->flags & 0x10000 ? effect->caster : target;
            if (event->flags & 0x20000)
                actor = effect->target;
            if (actor == -1)
                goto done;
            {
                sprite = (VICSprite *)scene->GetActorSpritePtr(actor);
                if (sprite) {
                    VIMatrix44 transform;
                    VIMatrix33 rotation;
                    if (sprite->type != VISPRITE_CSPRITE || (event->flags & 0xFFFF) == 0xFFFF)
                        scene->GetActorTransform(actor, transform);
                    else
                        sprite->CalcSlotWorldTransform((VICSpriteNodeID)(event->flags & 0xFFFF), actor, *scene, transform);
                    int axis = (event->flags >> 20) & 3;
                    if (axis) {
                        VIVect3 offset;
                        float angle = active->fade;
                        float amount = (float)sin(active->fA0) * 0.5f + 0.5f;
                        switch (axis) {
                        case 1:
                            spin.RotateHPR(VIVect3(0.0f, angle, 0.0f));
                            offset = VIVect3(event->scale + (event->f18 - event->scale) * amount, event->f24, 0.0f);
                            break;
                        case 2:
                            spin.RotateHPR(VIVect3(angle, 0.0f, 0.0f));
                            offset = VIVect3(0.0f, event->scale + (event->f18 - event->scale) * amount, event->f24);
                            break;
                        case 3:
                            spin.RotateHPR(VIVect3(0.0f, 0.0f, angle));
                            offset = VIVect3(event->f24, 0.0f, event->scale + (event->f18 - event->scale) * amount);
                            break;
                        }
                        spin.Mul(offset, turned);
                        active->fade += event->f20 * 2.0f * scene->particles.DeltaTime();
                        active->fA0 += event->f1C * scene->particles.DeltaTime();
                        if (active->fade > VI_2PI)
                            active->fade -= VI_2PI;
                        else if (active->fade < -VI_2PI)
                            active->fade += VI_2PI;
                        if (active->fA0 > VI_2PI)
                            active->fA0 -= VI_2PI;
                        else if (active->fA0 < -VI_2PI)
                            active->fA0 += VI_2PI;
                        transform.Mul(turned, position);
                    } else {
                        position = VIVect3(Row(transform, 3).x, Row(transform, 3).y, Row(transform, 3).z);
                    }
                    CopyRotation(rotation, transform);
                    active->emitter->SetLocation(position);
                    active->emitter->SetDirection(rotation);
                    active->emitter->Update();
                }
            }
        }
        if (active->attractor != -1) {
            actor = active->attractor & 0x10000 ? effect->caster : target;
            if (active->attractor & 0x20000)
                actor = effect->target;
            sprite = (VICSprite *)scene->GetActorSpritePtr(actor);
            if (sprite) {
                VIMatrix44 transform;
                if (sprite->type != VISPRITE_CSPRITE || (active->attractor & 0xFFFF) == 0xFFFF)
                    scene->GetActorTransform(actor, transform);
                else
                    sprite->CalcSlotWorldTransform((VICSpriteNodeID)(active->attractor & 0xFFFF), actor, *scene, transform);
                active->emitter->SetAttractor(VIVect3(Row(transform, 3).x, Row(transform, 3).y, Row(transform, 3).z), active->attraction);
            }
        } else {
            active->emitter->ClearAttractor();
        }
    }
done:
    if (first == true && event->f10 && (int)(scene->GetTime() - active->startTime) > event->f10) {
        active->Remove();
        inactive.AddTail(active);
    }
    return 0;
}

int VISpellEventDriver::ProcessLightningEvent()
{
    VIVect3 first;
    VIVect3 second;
    VIMatrix44 transform;
    VIVect3 from[2];
    VIVect3 to;
    int alive[2] = { 1, 1 };
    VIRaster *raster = scene->raster;
    VISpellEvent *event = lightning->event;
    ptrint source = lightning->actor;
    if (target == -1 || source == -1) {
        alive[0] = 0;
        alive[1] = 0;
    } else {
        if (!scene->GetActorSpritePtr(target))
            return -1;
        switch ((unsigned char)event->value) {
        case 0:
            GetNodeTransform(source, (VICSpriteNodeID)0, transform);
            from[0] = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
            break;
        case 1:
            GetNodeTransform(source, (VICSpriteNodeID)1, transform);
            from[0] = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
            break;
        case 2:
            GetNodeTransform(source, (VICSpriteNodeID)0, transform);
            first = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
            GetNodeTransform(source, (VICSpriteNodeID)1, transform);
            second = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
            from[0] = first;
            from[0] += second;
            from[0] *= 0.5f;
            break;
        case 3:
            GetNodeTransform(source, (VICSpriteNodeID)0, transform);
            from[0] = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
            GetNodeTransform(source, (VICSpriteNodeID)1, transform);
            from[1] = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
            break;
        }
        GetNodeTransform(target, (VICSpriteNodeID)0, transform);
        first = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
        GetNodeTransform(target, (VICSpriteNodeID)1, transform);
        second = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
        to = first;
        to += second;
        to *= 0.5f;
        if (!f28)
            f28 = new VILightning;
        if ((unsigned char)event->value == 3 && !f2C)
            f2C = new VILightning;
        if ((int)(scene->GetTime() - lightning->startTime) <= event->flags) {
            f28->SetCharge(1.0f);
            if (f2C)
                f2C->SetCharge(1.0f);
        }
        f28->SetColor(VIColor32F(event->scale, event->f18, event->f1C, 1.0f));
        f28->SetLocation(from[0], to);
        f28->SetMaxBranchCount(event->f10);
        f28->Update((int)(scene->particles.DeltaTime() * 1000.0f));
        f28->Render(*raster);
        alive[0] = f28->Charge() > 0.0f;
        if (f2C) {
            f2C->SetColor(VIColor32F(event->scale, event->f18, event->f1C, 1.0f));
            f2C->SetLocation(from[1], to);
            f2C->SetMaxBranchCount(event->f10);
            f2C->Update((int)(scene->particles.DeltaTime() * 1000.0f));
            f2C->Render(*raster);
            alive[1] = f2C->Charge() > 0.0f;
        }
    }
    if ((int)(scene->GetTime() - lightning->startTime) > event->flags && (!alive[0] || !alive[1])) {
        lightning->actor = -1;
        delete lightning;
        lightning = 0;
        if (f28) {
            delete f28;
            f28 = 0;
        }
        if (f2C) {
            delete f2C;
            f2C = 0;
        }
    }
    return 0;
}

// from -1 to 1, mostly near 0
static inline float RandomSpread()
{
    int a = rand();
    int b = rand();
    return ((float)a - (float)b) * (1.0f / 2147483648.0f);
}

// The spell that is on its way: where it is, how its particles, lights and models lie round it, and its end.
int VISpellEventDriver::ProcessProjectileEvent()
{
    VIMatrix44 transform;
    VIMatrix44 spin;
    VIVect3 to;
    VIVect3 first;
    VIVect3 second;
    VIVect3 goal;
    VIVect3 direction;
    VIVect3 firstOffset;
    VIVect3 secondOffset;
    float scale = 0.0f;
    VIVect3 side;
    VIVect3 up(0.0f, 1.0f, 0.0f);
    VIVect3 ahead;
    int done = 0;
    float left;
    float now;
    VISpellActiveEvent *active = projectile;
    if (target == -1) {
        done = 1;
    } else {
        if (!scene->GetActorSpritePtr(target))
            return -1;
        GetNodeTransform(target, (VICSpriteNodeID)4, transform);
        first = goal = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
        to = active->f14;
        to -= goal;
        float total = (goal - active->f20).Magnitude();
        left = to.Magnitude();
        direction = goal;
        direction -= active->f14;
        ahead = direction;
        side = up ^ ahead;
        up = ahead ^ side;
        side.Normalize();
        up.Normalize();
        ahead.Normalize();
        Row(transform, 0).Set(side.x, side.y, side.z, 0.0f);
        Row(transform, 1).Set(up.x, up.y, up.z, 0.0f);
        Row(transform, 2).Set(ahead.x, ahead.y, ahead.z, 0.0f);
        scale = LESSER(left * 0.6f, 1.0f);
        Row(transform, 3)[0] = active->f14.x;
        Row(transform, 3)[1] = active->f14.y;
        Row(transform, 3)[2] = active->f14.z;
        Row(transform, 3).w = 1.0f;
        switch ((active->event->flags >> 8) & 15) {
        case 0:
            if (!active->secondEmitter && active->secondActor < 0) {
                first = active->f14;
            } else {
                firstOffset = active->f2C[0];
                secondOffset = active->f2C[1];
                firstOffset *= scale;
                secondOffset *= scale;
                transform.Mul(firstOffset, first);
                transform.Mul(secondOffset, second);
            }
            break;
        case 1:
            spin.RotateHPR(VIVect3(0.0f, 0.0f, active->fade));
            active->fade += active->event->f1C * 5.0f * scene->particles.DeltaTime();
            if (active->secondEmitter || active->secondActor >= 0) {
                first = active->f2C[0];
                second = active->f2C[1];
                first *= scale;
                second *= scale;
                spin.Mul(first, firstOffset);
                spin.Mul(second, secondOffset);
                transform.Mul(firstOffset, first);
                transform.Mul(secondOffset, second);
            } else {
                active->fA0 += scene->particles.DeltaTime() * 3.0f;
                active->fA0 = LESSER(active->event->f18, active->fA0);
                first.Set(0.0f, 0.0f, 0.0f);
                first[0] = active->fA0 * scale;
                spin.Mul(first, second);
                transform.Mul(second, first);
            }
            break;
        case 2:
            if (active->secondEmitter || active->secondActor >= 0) {
                if (active->fade >= 1.0f) {
                    active->f44[0] = active->f5C[0];
                    active->f44[1] = active->f5C[1];
                    active->f5C[0].x = active->f2C[0].x + RandomSpread() * 0.2f;
                    active->f5C[0].y = active->f2C[0].y + RandomSpread() * 0.2f;
                    active->f5C[0].z = active->f2C[0].z + RandomSpread() * 0.05f;
                    active->f5C[1].x = active->f2C[1].x + RandomSpread() * 0.2f;
                    active->f5C[1].y = active->f2C[1].y + RandomSpread() * 0.2f;
                    active->f5C[1].z = active->f2C[1].z + RandomSpread() * 0.05f;
                    active->f5C[0] *= active->event->f18;
                    active->f5C[1] *= active->event->f18;
                    active->fade = 0.0f;
                }
                firstOffset = active->f5C[0];
                firstOffset -= active->f44[0];
                firstOffset *= active->fade;
                firstOffset += active->f44[0];
                firstOffset *= scale;
                secondOffset = active->f5C[1];
                secondOffset -= active->f44[1];
                secondOffset *= active->fade;
                secondOffset += active->f44[1];
                secondOffset *= scale;
                active->fade += scene->particles.DeltaTime() * 15.0f;
                transform.Mul(firstOffset, first);
                transform.Mul(secondOffset, second);
            } else {
                if (active->fade >= 1.0f) {
                    active->f44[0] = active->f5C[0];
                    active->f5C[0].x = RandomSpread() * 0.2f;
                    active->f5C[0].y = RandomSpread() * 0.2f;
                    active->f5C[0].z = RandomSpread() * 0.05f;
                    active->f5C[0] *= active->event->f18;
                    active->fade = 0.0f;
                }
                second = active->f5C[0];
                second -= active->f44[0];
                second *= active->fade;
                second += active->f44[0];
                second *= scale;
                active->fade += scene->particles.DeltaTime() * 15.0f;
                transform.Mul(second, first);
            }
            break;
        case 3: {
            if (active->secondEmitter || active->secondActor >= 0) {
                firstOffset = active->f2C[0];
                secondOffset = active->f2C[1];
                firstOffset *= scale;
                secondOffset *= scale;
                transform.Mul(firstOffset, first);
                transform.Mul(secondOffset, second);
            } else {
                first = active->f14;
            }
            float height = sinf((active->f14 - active->f20).Magnitude() / total * 3.1415926f) * total;
            float flat = 1.0f / active->event->scale;
            height *= flat * flat;
            height *= total;
            first.y += height;
            second.y += height;
            break;
        }
        }
        if (active->emitter) {
            active->emitter->SetLocation(first);
            active->emitter->SetDirection(direction);
            active->emitter->Update();
        }
        if (active->secondEmitter) {
            active->secondEmitter->SetLocation(second);
            active->secondEmitter->SetDirection(direction);
            active->secondEmitter->Update();
        }
        {
            VIMatrix44 look;
            VIVect3 hpr;
            if (active->actor != -1 || active->secondActor != -1) {
                VIVect3 side;
                VIVect3 up(0.0f, 1.0f, 0.0f);
                VIVect3 ahead;
                if (((active->event->flags >> 8) & 15) == 3) {
                    VIVect3 next;
                    ahead = direction;
                    ahead.Normalize();
                    ahead *= active->event->scale;
                    ahead *= scene->particles.DeltaTime();
                    ahead *= 2.0f;
                    next = active->f14 + ahead;
                    float height = sinf((next - active->f20).Magnitude() / total * 3.1415926f) * total;
                    float flat = 1.0f / active->event->scale;
                    height *= flat * flat;
                    height *= total;
                    next.y += height;
                    ahead = next - first;
                } else {
                    ahead = direction;
                }
                side = up ^ ahead;
                up = ahead ^ side;
                side.Normalize();
                up.Normalize();
                ahead.Normalize();
                look.Identity();
                Row(look, 0)[0] = side.x;
                Row(look, 0)[1] = side.y;
                Row(look, 0)[2] = side.z;
                Row(look, 1)[0] = up.x;
                Row(look, 1)[1] = up.y;
                Row(look, 1)[2] = up.z;
                Row(look, 2)[0] = ahead.x;
                Row(look, 2)[1] = ahead.y;
                Row(look, 2)[2] = ahead.z;
                look.ConvertToEulerZXY(hpr);
            }
            if (active->actor >= 0)
                scene->SetActorTransform(active->actor, hpr, 1.0f, first);
            if (active->secondActor >= 0)
                scene->SetActorTransform(active->secondActor, hpr, 1.0f, second);
        }
        direction.Normalize();
        direction *= active->event->scale;
        direction *= scene->particles.DeltaTime();
        active->f14 += direction;
        to = active->f14;
        to -= goal;
        now = to.Magnitude();
    }
    if (done == 1 || (now >= left && now < 3.0f)) {
        inactive.AddTail(active);
        projectile = 0;
    }
    return 0;
}

// for a matrix that only turns and moves
static inline void Invert(VIMatrix44 &to, const VIMatrix44 &from)
{
    to.Transpose(from);
    to.row[3][0] = -(to.row[0][3] * to.row[0][0] + to.row[1][3] * to.row[1][0] + to.row[2][3] * to.row[2][0]);
    to.row[3][1] = -(to.row[0][3] * to.row[0][1] + to.row[1][3] * to.row[1][1] + to.row[2][3] * to.row[2][1]);
    to.row[3][2] = -(to.row[0][3] * to.row[0][2] + to.row[1][3] * to.row[1][2] + to.row[2][3] * to.row[2][2]);
    to.row[0][3] = 0.0f;
    to.row[1][3] = 0.0f;
    to.row[2][3] = 0.0f;
}

int VISpellEventDriver::NewPlayTargetProjectile(VISpellEvent *event)
{
    VIMatrix44 transform;
    VIMatrix44 inverse;
    VIVect3 first;
    VIVect3 second;
    VIVect3 middle;
    VISpellEventDriver *driver;
    for (int i = 0; i < effect->numTargets + 1; i++) {
        driver = 0;
        if (event->id & 1 && i == 0)
            driver = effect->AddSpellEventDriver(&effect->effect->targetEvents, effect->target);
        if (event->id & 2 && i != 0)
            driver = effect->AddSpellEventDriver(&effect->effect->otherEvents, effect->targets[i - 1]);
        if (target != -1 && driver) {
            VISpellActiveEvent *created = new VISpellActiveEvent(event, scene);
            created->startTime = scene->GetTime();
            VICSprite *sprite = (VICSprite *)scene->GetActorSpritePtr(target);
            if (sprite && sprite->type == VISPRITE_CSPRITE && (event->flags >> 12) & 1) {
                VICSprite *holder = (VICSprite *)scene->GetActorSpritePtr(target);
                if (!holder)
                    return -1;
                int held = -1;
                if (holder->ItemHasProjectile((VICSpriteAttachSlot)0))
                    held = holder->GetItemProjectile((VICSpriteAttachSlot)0);
                else if (holder->items[1].sprite != -1)
                    held = holder->items[1].sprite;
                if (held >= 0) {
                    created->actor = scene->CreateActor(VIVect3(0.0f, -8000.0f, 0.0f), VIVect3(0.0f, 0.0f, 0.0f), 1.0f, held);
                    scene->SetActorCollideable(created->actor, 0);
                }
            }
            if (event->value >= 0) {
                created->emitter = new VIParticleEmitter;
                VIParticleSystem *system = &scene->particles;
                created->emitter->Create(system, system->ParticleDefinition(event->value));
            }
            switch ((event->flags >> 8) & 15) {
            case 0:
                break;
            case 1:
                if ((event->flags & 0xFF) == 3)
                    created->fade = 0.0f;
                else
                    created->fade = rand() * 0.00018702075f;
                created->fA0 = 0.0f;
                break;
            case 2:
                created->fade = 1.0f;
                break;
            }
            if (sprite->type != VISPRITE_CSPRITE) {
                created->f14 = scene->GetActorLocation(target);
                created->f5C[0].Set(0.0f, 0.0f, 0.0f);
            } else {
                switch ((unsigned char)event->flags) {
                case 0:
                    GetNodeTransform(target, (VICSpriteNodeID)0, transform);
                    created->f14 = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
                    created->f5C[0].Set(0.0f, 0.0f, 0.0f);
                    break;
                case 1:
                    GetNodeTransform(target, (VICSpriteNodeID)1, transform);
                    created->f14 = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
                    created->f5C[0].Set(0.0f, 0.0f, 0.0f);
                    break;
                case 2:
                    GetNodeTransform(target, (VICSpriteNodeID)0, transform);
                    first = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
                    GetNodeTransform(target, (VICSpriteNodeID)1, transform);
                    second = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
                    created->f14 = first;
                    created->f14 += second;
                    created->f14 *= 0.5f;
                    created->f5C[0].Set(0.0f, 0.0f, 0.0f);
                    break;
                case 3:
                    GetNodeTransform(target, (VICSpriteNodeID)0, transform);
                    first = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
                    GetNodeTransform(target, (VICSpriteNodeID)1, transform);
                    second = VIVect3(Row(transform, 3)[0], Row(transform, 3)[1], Row(transform, 3)[2]);
                    created->f14 = first;
                    created->f14 += second;
                    created->f14 *= 0.5f;
                    scene->GetActorTransform(target, transform);
                    Invert(inverse, transform);
                    inverse.Mul(first, created->f2C[0]);
                    inverse.Mul(second, created->f2C[1]);
                    inverse.Mul(created->f14, middle);
                    created->f2C[0] -= middle;
                    created->f2C[1] -= middle;
                    if ((event->flags >> 12) & 1) {
                        VICSprite *holder = (VICSprite *)scene->GetActorSpritePtr(target);
                        if (!holder)
                            return -1;
                        int held = -1;
                        if (holder->ItemHasProjectile((VICSpriteAttachSlot)0))
                            held = holder->GetItemProjectile((VICSpriteAttachSlot)0);
                        else if (holder->items[1].sprite != -1)
                            held = holder->items[1].sprite;
                        if (held >= 0) {
                            created->secondActor = scene->CreateActor(VIVect3(0.0f, -8000.0f, 0.0f), VIVect3(0.0f, 0.0f, 0.0f), 1.0f, held);
                            scene->SetActorCollideable(created->secondActor, 0);
                        }
                    }
                    if (event->value >= 0) {
                        created->secondEmitter = new VIParticleEmitter;
                        VIParticleSystem *system = &scene->particles;
                        created->secondEmitter->Create(system, system->ParticleDefinition(event->value));
                    }
                    created->f5C[0] = created->f2C[0];
                    created->f5C[1] = created->f2C[1];
                    break;
                }
            }
            created->f20 = created->f14;
            driver->projectile = created;
        }
    }
    return 0;
}
