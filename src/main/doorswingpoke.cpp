// DoorSwing::msg_poke (unit main/Container), on its own: it needs the world's door tables, which container.cpp does not see.
#include "gameobject.h"
#include "texture.h"
#include "net.h"
#include "vec.h"

void objectAddToRunList(GameObject *o);
void worldSetDoorCollision(_worldHeader *w, int door, int on);
int strcmp(const char *a, const char *b);
void playerPlaySound(int who, int sound);
void hudSetInfoMessage(unsigned short *text, int time, int a, char b);

// The angle of a door, as a cosine and a sine.
inline float doorCos(short door) { return world->doors[door].cosine * 0.00003051851f; }
inline float doorSin(short door) { return world->doors[door].sine * 0.00003051851f; }

// Poked: a door with a "key" script only opens when that script allows it (else it says it is locked); an unlocked one starts
// swinging, away from the poker: side is the side (+1 or -1) from which side of the door the player stands.
void DoorSwing::msg_poke(int who)
{
    if (who != -10 && findTagString("key", 0) && scriptStart(findTagString("key", 0)) == 0) {
        char *kind = findTagString("sound", 0);
        if (kind) {
            if (strcmp(kind, "jail") == 0)
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "door_jail_locked.anm"), this, 1.0f);
        } else {
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "door_wd_locked.anm"), this, 1.0f);
        }
        playerPlaySound(who, 7);
        hudSetInfoMessage(textGetString("DoorLocked"), 0xB4, -1, 0);
        return;
    }
    flags &= 0xFFEFFFFF;
    objectAddToRunList(this);
    if (door >= 0) {
        speed = 600.0f;
        char *kind = findTagString("sound", 0);
        if (kind) {
            if (strcmp(kind, "jail") == 0)
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "door_jail_open.anm"), this, 1.0f);
        } else {
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "door_wd_open.anm"), this, 1.0f);
        }
        worldSetDoorCollision(world, door, 0);
        float c = doorCos(door);
        float s = doorSin(door);
        Point3 at(world->doors[door].x * 0.25f, world->doors[door].y * 0.25f, world->doors[door].z * 0.25f);
        Point3 hinge;
        if (world->entries[world->doors[door].first].flags & 0x40) {
            hinge.x = at.x * c + at.y * s;
            hinge.y = at.x * s - at.y * c;
        } else {
            hinge.x = at.x * c - at.y * s;
            hinge.y = at.x * s + at.y * c;
        }
        hinge.z = 0.0f;
        if (who == -10)
            who = 0;
        Point3 *p = &player[who].creature->pos;
        Point3 rel(p->x - hinge.x, p->y - hinge.y, p->z);
        if (rel.x * c + rel.y * s < hinge.z)
            side = 1;
        else
            side = -1;
        if (world->entries[world->doors[door].first].flags & 0x40)
            side = -side;
        flags |= 1;
    }
}
