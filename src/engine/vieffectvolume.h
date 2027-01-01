// VIEffectVolume: a box with falling leaves, shafts of light, fog on the ground or dust in it (srs/VIEffectVolume).
#ifndef VIEFFECTVOLUME_H
#define VIEFFECTVOLUME_H

#include "../ptrint.h"
#include "visprite.h"

enum VIEffectVolumeType { VIEFFECTVOLUME_NONE, VIEFFECTVOLUME_LEAVES, VIEFFECTVOLUME_SHAFTS, VIEFFECTVOLUME_FOG, VIEFFECTVOLUME_DUST };

class VIEffectVolume {
public:
    enum { FOLLOWS_SUN = 2 };

    struct Leaf {
        int alive;              // 0x00: 2 on the ground
        int kind;               // 0x04
        float frame;            // 0x08
        VIVect3 at;             // 0x0C
        float ground;           // 0x18
        float speed;            // 0x1C
        float alpha;            // 0x20
    };

    struct Shaft {
        int alive;              // 0x00
        VIVect3 at;             // 0x04
        float width;            // 0x10: half of it
        float height;           // 0x14
        float age;              // 0x18
        float life;             // 0x1C
    };

    struct Fog {
        int alive;              // 0x00
        VIVect3 at;             // 0x04
        int card;               // 0x10
        float width;            // 0x14
        float height;           // 0x18
        float age;              // 0x1C
        float life;             // 0x20
    };

    struct Dust {
        int alive;              // 0x00
        VIVect3 at;             // 0x04
        int card;               // 0x10
        int firstCard;          // 0x14
        float width;            // 0x18
        float height;           // 0x1C
        float age;              // 0x20
        float turns;            // 0x24
        float life;             // 0x28
        float rate;             // 0x2C: 1 / its life
        VIVect3 to;             // 0x30
    };

    VIEffectVolume();
    ~VIEffectVolume();
    static int GlobalInit(VIScene *scene);
    static void GlobalFree();
    int Init(const VIBBox &newBox);
    void Free();
    VIEffectVolumeType Type() const;
    void SetType(VIEffectVolumeType newType, float newDensity);
    float Density() const;
    void SetDensity(float newDensity);
    unsigned int Flags() const;
    void SetFlags(unsigned int newFlags);
    void OnResize(const VIBBox &newBox);
    int Surface(int layer) const;
    int AttachSurface(int layer, int surface);
    int DetachSurface(int layer);
    void DetachAllResources();
    int AllocParticles();
    void FreeParticles();
    int Process(float seconds);
    int ProcessFallingLeaves(float seconds);
    int ProcessLightShafts(float seconds);
    int ProcessGroundFog(float seconds);
    int ProcessDustStorm(float seconds);
    int Render(VICamera &camera, VIMatrix44 &world);
    int RenderFallingLeaves(VICamera &camera, VIMatrix44 &world);
    int RenderLightShafts(VICamera &camera, VIMatrix44 &world);
    int RenderGroundFog(VICamera &camera, VIMatrix44 &world);
    int RenderDustStorm(VICamera &camera, VIMatrix44 &world);
    VIMatrix44 PrepareBillboardTransform(const VIMatrix44 &view, const VIMatrix44 &world, VIMatrix44 *transform);

    static VIScene *mScene;

    long lastTime;              // 0x00
    VIBBox box;                 // 0x08
    int restarted;              // 0x20: the particles are new: spread their ages
    VIEffectVolumeType type;    // 0x24
    float f28;                  // 0x28: 1 for the shortest life of the particles
    float density;              // 0x2C
    float range;                // 0x30: how far it is seen
    float from;                 // 0x34: hour of the day
    float until;                // 0x38
    unsigned int flags;         // 0x3C
    int surfaces[2];            // 0x40: -1 for none
    int changed;                // 0x48
    ptrint materials[2];        // 0x4C
    int count;                  // 0x54
    void *particles;            // 0x58
    float strength;             // 0x5C
    float shown;                // 0x60: 0 to 1, by the distance
};

class VIEffectVolumeSprite : public VISprite {
public:
    VIEffectVolumeSprite();
    virtual ~VIEffectVolumeSprite();
    virtual int GetInstType(VIScene &scene) const;
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int pass);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    int Init(const VIBBox &newBox);
    VIEffectVolume &EffectVolume();

    VIBBox box;                 // 0x40
    VIEffectVolume volume;      // 0x58
};

#endif
