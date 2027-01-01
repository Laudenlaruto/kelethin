// VICSprite: a character. VISprite and its other classes: visprite.h, VIHSprite: vihsprite.h.
#ifndef VICSPRITE_H
#define VICSPRITE_H

#include "vihsprite.h"
#include "vicollide.h"
#include "viparticlesystem.h"

enum VICSpriteAnimID { VICSPRITE_IDLE };
enum VICSpriteAttachSlot {};
enum VICSpriteAttackType { VICSPRITE_ATTACK_NONE = 11 };
enum VICSpriteNodeID {};
enum VICSpriteTextSlot {};
enum VICSpriteArmorSlot { VICSPRITE_HELM = 5 };
enum VICSpriteArmorSet { VICSPRITE_ARMOR_NONE };
enum VICSpriteTint { VICSPRITE_TINT_NONE };
enum VICSpriteNameColor {};
enum VICSpriteSkelType {};
enum VICSpriteRace { VICSPRITE_RACE_NONE = 9 };
enum VICSpriteSex {};

void VITrailFxEnd(VITrailFx *trail);

// What a character can wear: the numbers of the textures and the colors, all static.
class VICSpriteCust {
public:
    static int SetResources(VIRaster &raster, VIDictionary &dictionary);
    static int GetArmorSetTexture(VICSpriteRace race, VICSpriteArmorSet set, VICSpriteTextSlot slot);
    static int GetHairTexture(int i);
    static int GetFaceTexture(int a, int b, VICSpriteRace race, VIDictionary &dictionary);
    static int GetFaceResourceID(int face, int variant, VICSpriteRace kind);
    static int GetRobeTexture(int robe, VICSpriteTextSlot slot);
    static int GetHelm(VICSpriteArmorSet set);
    static const VIColor32 &GetTintColor(VICSpriteTint tint);

    static VIColor32 Tints[15];
    static int Helm[9];
    static int Robe[4][2];
    static unsigned int Race[11][4][2];     // names of faces
    static int Armor[9][5];
    static int Hair[8];
    static int HairNull;
};

// Particles from a node, all the time or when an animation comes to a trigger.
struct VICSpritePartEmitter {
    // enums, by the order of the copies in VICSprite::Copy
    enum BIND { BIND_NONE, BIND_EVENT };
    enum KIND { KIND0 };

    VICSpritePartEmitter() { definition = -1; flags = 0; node = -1; trigger = 0; duration = 0; bound = BIND_NONE; inWorld = KIND0; animation = VICSPRITE_IDLE; started = 0; }

    int definition;             // 0x000: -1 for none
    VIParticleEmitter emitter __attribute__((aligned(16)));     // 0x010
    BIND bound;                 // 0x3F0: BIND_EVENT if an event of an animation starts it, for a time only
    int flags;                  // 0x3F4
    int node;                   // 0x3F8
    KIND inWorld;               // 0x3FC
    VICSpriteAnimID animation;  // 0x400
    int trigger;                // 0x404: its name
    int duration;               // 0x408
    long started;               // 0x410
};

class VICSprite : public VIHSprite {
public:
    // What the two halves of the body play, and what is heard.
    struct AnimInfo {
        int animation[2];       // 0x00: -1 for none
        float speed;            // 0x08
        VIPlaybackType type;    // 0x0C
        int priority[2];        // 0x10
        int sound[2];           // 0x18: -1 for none
        float f20[2];
        float f28[2];
        int soundChannel;       // 0x30

        AnimInfo()
        {
            animation[0] = animation[1] = -1;
            speed = 1.0f;
            type = VIPLAYBACK_LOOP;
            priority[0] = priority[1] = 0;
            sound[0] = sound[1] = -1;
            soundChannel = 0;
            f20[0] = f20[1] = 1.0f;
            f28[0] = f28[1] = 0.0f;
        }
    };
    struct TextSlot {
        unsigned int flags;     // 0x00: 1 while a robe covers it
        int material;           // 0x04: -1 for none
        int layer;              // 0x08
        int texture;            // 0x0C
        VICSpriteArmorSet set;  // 0x10
        VICSpriteTint tint;     // 0x14

        TextSlot() { texture = -1; flags = 0; material = -1; layer = -1; set = VICSPRITE_ARMOR_NONE; tint = VICSPRITE_TINT_NONE; }
    };
    struct Item {
        int node;               // 0x00: -1 for none
        VICSpriteAttackType type;   // 0x04
        int sprite;             // 0x08: -1 for none
    };
    struct Playing {
        VICSpriteAnimID animation;  // 0x00
        int play;               // 0x04: -1 for none
        VIPlaybackType f8;
        int sound;              // 0x0C: -1 for none
    };
    struct Sound {
        int sound;              // 0x00: -1 for none
        float volume;           // 0x04
        int handle;             // 0x08: -1 for none

        Sound() { sound = -1; volume = 0.0f; handle = -1; }
    };

    struct TrailLook {
        int slot;               // 0x00
        VIColor32F color;       // 0x04
    };

    VICSprite();
    virtual ~VICSprite();
    virtual int GetInstType(VIScene &scene) const;
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int QueryIntersection(const VIBBox &box, VIQueryTriList &list, const VIMatrix44 &matrix, VIScene &scene);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *device, VICollide &collide);
    int Clear();
    int SetDeath(int isDead, int now, VIScene &scene);
    int SetAttackAction(VICSpriteAttachSlot slot, VIScene &scene);
    int SetAttackAltAction(VICSpriteAttachSlot slot, VIScene &scene);
    int AttachItem(int sprite, VICSpriteAttachSlot slot, VICSpriteAttackType type, int item, VIScene &scene);
    int SetName(const char *name, VICSpriteNameColor nameColor, VIScene &scene);
    int SetFace(int face, VIScene &scene);
    int SetRobe(int wears, int robe, VICSpriteTint tint, VIScene &scene);
    int SetArmorSlot(VICSpriteArmorSlot slot, VICSpriteArmorSet set, VICSpriteTint tint, VIScene &scene);
    int SetHair(int newHair, int length, int tail, VIScene &scene);
    int SetHelm(VICSpriteArmorSet set, VICSpriteTint tint, VIScene &scene);
    int SetAnimation(VICSpriteAnimID animation, int half, VIScene &scene);
    int SetItemAction(int slot, VIScene &scene);
    int ProcessWeaponTrails(VICamera &camera, VIScene &scene, VIMatrix44 &matrix);
    int CreateParticleEmitters(VIScene &scene);
    int UpdateParticleEmitters(VICamera &camera, VIScene &scene, VIRaster &raster, VIMatrix44 &modelView);
    int Process(VICamera &camera, const VIVect3 &at, VIScene &scene);
    int SetDefaults(VIScene &scene);
    int SetDefaultEntries();
    int Share(VIScene &scene, VIRaster *raster);
    int SetAnimPriorities();
    int SetAnimSoundChannels();
    int CalcVolumeAndPan(VICamera &camera, const VIVect3 &at, float &volume, float &pan);
    int Init(VICSpriteSkelType newSkeleton, VICSpriteRace newRace, VICSpriteSex newSex, float newScale, int holds);
    int SetAction(VICSpriteAnimID id, VIScene &scene);
    int SetLocomotion(VICSpriteAnimID id, VIScene &scene);
    int IsActionComplete(int which);
    int DetachItem(VICSpriteAttachSlot slot, VIScene &scene);
    int SetSkinsVisible(int visible, VIScene &scene);
    int SetIsPlayer(int isPlayer);
    int SetArmorSet(VICSpriteArmorSet set, VICSpriteTint tint, VIScene &scene);
    int SetWeaponTrail(int on, VIColor32F &color);
    int CalcSlotWorldTransform(VICSpriteNodeID slot, ptrint actor, VIScene &scene, VIMatrix44 &result);
    int InitTextSlots(VIRaster &raster);
    int CalcLODOffDist(VIScene &scene);
    VICSpriteSkelType GetSkeletonType();
    VICSpriteRace GetRace();
    VICSpriteSex GetSex();
    VICSpriteAttackType GetItemAttackType(VICSpriteAttachSlot slot);
#ifdef VICSPRITE_PROJECTILE     // vispelleventdriver_process.cpp, where retail expands them; the functions themselves are in vicsprite_4.cpp
    int ItemHasProjectile(VICSpriteAttachSlot slot) { return items[slot].sprite != -1; }
    int GetItemProjectile(VICSpriteAttachSlot slot) { return items[slot].sprite; }
#else
    int ItemHasProjectile(VICSpriteAttachSlot slot);
    int GetItemProjectile(VICSpriteAttachSlot slot);
#endif
    int IsDead();

    // One number for every action that was started.
    int StartAction(VICSpriteAnimID action, VIScene &scene)
    {
        if (skeleton == 1) {
            if (SetAnimation(action, 0, scene))
                lastAction = nextAction;
            if (SetAnimation(action, 1, scene) < 0)
                return -1;
        } else {
            if (SetAnimation(action, 0, scene))
                lastAction = nextAction;
        }
        nextAction++;
        return nextAction - 1;
    }

    // BPU and BPL: of the upper and the lower half of the body
    static const unsigned int PrimSoundRefID, PrimSoundBPURefID, PrimSoundBPLRefID;
    static const unsigned int SecSoundRefID, SecSoundBPURefID, SecSoundBPLRefID;
    static const unsigned int Particle1RefID, Particle1BPURefID, Particle1BPLRefID;
    static const unsigned int Particle2RefID, Particle2BPURefID, Particle2BPLRefID;

    VIArray<VICSpritePartEmitter> &Emitters() { return emitters; }
    const float &AnimSpeed(VICSpriteAnimID id) const { return animations[id].speed; }
    const VIPlaybackType &AnimType(VICSpriteAnimID id) const { return animations[id].type; }

    static unsigned int FontResourceID;
    static VIColor32 NameColors[3];

    int flags;                  // 0x0190: 1 if it holds items
    VICSpriteSkelType skeleton; // 0x0194: 1 for two halves with animations of their own
    VICSpriteRace race;         // 0x0198
    VICSpriteSex sex;           // 0x019C
    int palette;                // 0x01A0
    int bonds;                  // 0x01A4: a VIRefMap
    AnimInfo animations[66];    // 0x01A8
    int skins[1];               // 0x0F10
    int nodeIDs[9];             // 0x0F14: 3 for the name, 8 for the helm
    TextSlot textSlots[19];     // 0x0F38
    struct Hair {
        Hair() { style = 0; length = 2; tail = 1; }

        int style;              // 0x00
        int length;             // 0x04
        int tail;               // 0x08
    } hair;                     // 0x1100
    Item items[3];              // 0x110C
    int attached[6];            // 0x1130: the items, 3 the skin, 4 the name, 5 the helm
    VICapsule capsule;          // 0x1148: what is run into
    int dead;                   // 0x1168
    Playing before[2];          // 0x116C
    Playing playing[2];         // 0x118C
    int unknown11AC;
    long blink;                 // 0x11B0
    long f11B8;
    TrailLook trailLook;        // 0x11C0
    int unknown11D4;
    long trailTime;             // 0x11D8
    VITrailFx *trail;           // 0x11E0
    int trailAction;            // 0x11E4
    int lastAction;             // 0x11E8
    int nextAction;             // 0x11EC
    Sound sound;                // 0x11F0
    long emitterTime;           // 0x1200
    VIArray<VICSpritePartEmitter> emitters; // 0x1208
};

#endif
