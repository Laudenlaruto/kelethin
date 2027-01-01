// VISprite, what an actor looks (or sounds) like, and the sprites that need no more than numbers of resources. The others: vihsprite.h, vicsprite.h,
// viparticlesprite.h, vieffectvolume.h.
#ifndef VISPRITE_H
#define VISPRITE_H

#include "viscenefwd.h"
#include "vimath.h"
#include "vicolor.h"
#include "vidictionary.h"

class VISprite : public VIResource {
public:
    VISprite();
    virtual ~VISprite();
    virtual int GetInstType(VIScene &scene) const;
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int QueryEmitters(VIScene &scene, const VIMatrix44 &world, VIEmitterQuery &query);
    virtual int QueryIntersection(const VIBBox &box, VIQueryTriList &list, const VIMatrix44 &matrix, VIScene &scene);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    VISpriteType GetType();
    const VIBBox &GetBBox();
    const VISphere &GetBSphere();
    float GetOffDist();

    void CopyBounds(const VISprite &sprite)
    {
        bounds = sprite.bounds;
        sphere = sprite.sphere;
        lodOffDistance = sprite.lodOffDistance;
        type = sprite.type;
    }
    // A sprite about its own place, as far away as its radius.
    void SetRadius(float radius)
    {
        sphere.r = radius;
        sphere.c.Set(0.0f, 0.0f, 0.0f);
        const VISphere &s = sphere;
        VIVect3 &min = bounds.min;
        min = s.c;
        {
            float r = s.r;
            min.x -= r;
            min.y -= r;
            min.z -= r;
        }
        VIVect3 &max = bounds.max;
        max = s.c;
        {
            float r = s.r;
            max.x += r;
            max.y += r;
            max.z += r;
        }
    }

    VIBBox bounds;              // 0x08
    VISphere sphere;            // 0x20
    float lodOffDistance;       // 0x30: seen from this far
    VISpriteType type;          // 0x34
    int shared;                 // 0x38: another sprite it holds, or -1
    // The table of the virtual functions is at 0x3C.
};

class VISimpleSprite : public VISprite {
public:
    VISimpleSprite();
    virtual ~VISimpleSprite();
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int QueryIntersection(const VIBBox &box, VIQueryTriList &list, const VIMatrix44 &transform, VIScene &scene);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    int GetPrimBuffer() const;
    int GetMaterialPal() const;
    int SetMaterialPal(int pal, VIDictionary &dict, VIRaster &raster);
    int SetMaterialPalDither(int dither, VIRaster &raster);

    int primBuffer;             // 0x40: -1 for none
    int collBuffer;             // 0x44: -1 for none
    int materialPal;            // 0x48: -1 for none
};

class VIPointSprite : public VISprite {
public:
    VIPointSprite();
    virtual ~VIPointSprite();
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    int Init(VIPointType newType);
    int ClampScale(VIMatrix44 &m);
    VIPointType GetPointType();

    VIPointType pointType;      // 0x40
};

class VISkinSprite : public VISprite {
public:
    VISkinSprite();
    virtual ~VISkinSprite();
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    int SetVisible(int visible);
    int GetMaterialPal() const;
    int SetMaterialPal(int pal, VIRaster &raster, VIDictionary &dictionary);

    int flags;                  // 0x40: 1 while it is not shown
    int primBuffer;             // 0x44: -1 for none
    int materialPal;            // 0x48: -1 for none
};

class VIFloraSprite : public VISprite {
public:
    VIFloraSprite();
    virtual ~VIFloraSprite();
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    int GetPrimBuffer() const;
    int GetMaterialPal() const;
    int SetMaterialPal(int pal, VIDictionary &dict, VIRaster &raster);
    int SetMaterialPalDither(int on, VIRaster &raster);

    int primBuffer;             // 0x40: -1 for none
    int materialPal;            // 0x44: -1 for none
};

// Up to five sprites, each for one distance.
class VILODSprite : public VISprite {
public:
    struct Level {
        float distance;         // 0x00: up to here
        int sprite;             // 0x04
    };

    VILODSprite();
    virtual ~VILODSprite();
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int rasterFlags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &result);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &result);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int QueryIntersection(const VIBBox &box, VIQueryTriList &list, const VIMatrix44 &matrix, VIScene &scene);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    int SetVisible(int visible);
    int SetLevelSprite(int level, int sprite, VIScene &scene);
    int GetNumLevels();
    int GetLevelSprite(int level);

    int flags;                  // 0x40: 1 while it is not shown
    int count;                  // 0x44
    Level levels[5];            // 0x48
};

// Up to five sprites, each with a place in this one.
class VIGroupSprite : public VISprite {
public:
    struct Member {
        int sprite;             // 0x00
        VIVect3 position;       // 0x04
        float scale;            // 0x10
        VIVect3 hpr;            // 0x14
    };

    VIGroupSprite();
    virtual ~VIGroupSprite();
    virtual int GetInstType(VIScene &scene) const;
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int QueryEmitters(VIScene &scene, const VIMatrix44 &world, VIEmitterQuery &query);
    virtual int QueryIntersection(const VIBBox &box, VIQueryTriList &triangles, const VIMatrix44 &world, VIScene &scene);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    int CalcMemberTransform(int member, VIMatrix44 &matrix);
    int GetNumMembers();
    int GetMemberSprite(int index);

    int count;                  // 0x40
    Member members[5];          // 0x44
};

class VIPointLight : public VISprite {
public:
    VIPointLight();
    virtual ~VIPointLight();
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    int ClampScale(VIMatrix44 &m);
    int Init(float radius, const VIColor32F &newColor);
    int SetColor(VIColor32F &c);
#ifdef VIPOINTLIGHT_GETCOLOR    // viscene_timeofday.cpp, where retail expands it
    VIColor32F GetColor() const { return color; }
#else
    VIColor32F GetColor() const;
#endif

    VIColor32F color;           // 0x40
};

class VISoundSprite : public VISprite {
public:
    enum ATTENUATIONMODE { ATTENUATE_0, ATTENUATE_1, ATTENUATE_2 };

    VISoundSprite();
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual ~VISoundSprite();
    virtual int GetInstType(VIScene &scene) const;
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *device, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *device, VICollide &collide);
    ATTENUATIONMODE AttenuationMode() const;
    void SetAttenuationMode(ATTENUATIONMODE mode);
    int IsPanEnabled() const;
    void EnablePan(bool on);
    float Volume() const;

    int sound;                  // 0x40
    int handle;                 // 0x44: -1 while it is not heard
    int stamp;                  // 0x48: of the last update that heard it
    ATTENUATIONMODE attenuation;    // 0x4C
    int pan;                    // 0x50
    float volume;               // 0x54
};

class VIStreamAudioSprite : public VISprite {
public:
    enum PRIORITY { PRIORITY_0 };   // not of the type of a plain number: the order of the copies in Copy()

    VIStreamAudioSprite();
    virtual ~VIStreamAudioSprite();
    virtual int GetInstType(VIScene &scene) const;
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int QueryEmitters(VIScene &scene, const VIMatrix44 &world, VIEmitterQuery &query);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    int ClampScale(VIMatrix44 &m);
    int Init(const VIBBox &box);
    int IsLooping() const;
    int GetPriority() const;
    const char *GetRelativePathname() const;

    int looping;                // 0x40: read as an int by VIESFParse
    PRIORITY priority;          // 0x44
    char name[128];             // 0x48
};

// The name over an actor.
class VINameSprite : public VISprite {
public:
    // A name that is drawn after everything else.
    struct NameDefer {
        float depth;            // 0x00
        int font;               // 0x04
        char name[32];          // 0x08
        VIColor32F color;       // 0x28
        VIRect rect;            // 0x38: of the screen
        VIMatrix44 matrix __attribute__((aligned(16)));     // 0x50
    };

    VINameSprite();
    virtual ~VINameSprite();
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    static int RasterDeferred(VIRaster &raster);
    int Init(const char *newName, int newFont, const VIColor32F &newColor, VIRaster *raster);
    int Clear();
    int SetName(const char *newName);
    int SetColor(const VIColor32F &color);

    static int NumNameDefers;
    static NameDefer NameDefers[24];

    int font;                   // 0x40: -1 for none
    char name[32];              // 0x44
    VIColor32F color;           // 0x64
};

#endif
