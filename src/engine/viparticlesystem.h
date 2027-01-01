// VIParticleSystem, its definitions and the emitters. The attributes are in viparticle.h.
#ifndef VIPARTICLESYSTEM_H
#define VIPARTICLESYSTEM_H

#include "../ptrint.h"
#include "viscenefwd.h"
#include "vilist.h"
#include "viparticle.h"
#include "vidictionary.h"

class VIParticleDefinition : public VIParticleDefinitionEx, public VIResource {
public:
#ifdef VIPARTICLEDEFINITION_CTOR // viparticlesystem_definitions.cpp, where retail expands them
    VIParticleDefinition() { blendMode = BLEND_0; zWrite = 0; zTest = 1; texture = -1; material = -1; textureConfiguration = TEXTURES1; raster = 0; }
    ~VIParticleDefinition() {}
#else
    VIParticleDefinition();
    ~VIParticleDefinition();
#endif
    int Create(VIRaster &newRaster);
    int Destroy(VIRaster &fromRaster, VIDictionary &dictionary);
    void SetBlendMode(BLENDMODE mode);
    void SetZWrite(bool write);
    void SetZTest(bool test);
    int Texture() const;
    void SetTexture(int newTexture, VIRaster &newRaster, VIDictionary &dictionary);
    void SetTextureConfiguration(int index);

    bool HasId() const { return id != 0; }

    VIRaster *raster;           // 0x304
    ptrint material;            // 0x308: -1 for none
    int texture;                // 0x30C: -1 for none
};

class VIParticle : public VILNode {
public:
    float age;                  // 0x10: 0 to 1
    float ageRate;              // 0x14: 1 / the seconds that it lives
    float drag;                 // 0x18
    float colorRate;            // 0x1C
    VIVect3 position;           // 0x20
    VIVect3 velocity;           // 0x2C
    VIColor32F color;           // 0x38
    VIColor32F colorGrowth;     // 0x48
    float size;                 // 0x58
    float growth;               // 0x5C
    float gravity;              // 0x60
    int frame;                  // 0x64: of the texture
};

// Mixes a motif of the definition into the attributes of an emitter.
class VIMotifBlender : public VILNode {
public:
    VIMotifBlender();
    ~VIMotifBlender();
    float Factor() const;
    void SetFactor(float value);
    VIParticleMotif *Motif();

    VIParticleMotif *motif;     // 0x10
    float factor;               // 0x14: 0 to 1
    int changed;                // 0x18
};

class VIParticleSystem {
public:
    VIParticleSystem();
    int Init(long now, VIRaster *newRaster, int count);
    int Clear(VIDictionary &dictionary);
    int CreateParticleDefinition(int use);
    int ReleaseParticleDefinition(int index, VIDictionary &dictionary);
    int Render(long now, VIRaster &raster);
    ~VIParticleSystem();
    void Purge();
    VIParticleDefinition *ParticleDefinition(int index);
    int ShareParticleDefinition(int i);
    int ReleaseAllParticleDefinitions(VIDictionary &dictionary);
    long Time() const;
    float DeltaTime() const;

    VIRaster *raster;           // 0x00
    long time;                  // 0x08
    float delta;                // 0x10: the average of the last times in seconds
    float deltas[8];            // 0x14
    VILList emitters;           // 0x34
    VILList unused;             // 0x40: VIParticle
    int particleCount;          // 0x4C
    VIParticle *particles;      // 0x50
    VIPool<VIParticleDefinition *> definitions; // 0x54
};

class VIParticleEmitter : public VILNode {
public:
    VIParticleEmitter();
    int Create(VIParticleSystem *newSystem, VIParticleDefinition *newDefinition);
    void SetDirection(const VIVect3 &direction);
    int Update();
    void BlendMotifs();
    VIBBox StaticBounds() const;
    VIBBox Bounds() const;
    void RecomputeStaticBBox();
    ~VIParticleEmitter();
    void Destroy();
    const VIMatrix44 &Space() const;
    void SetSpace(const VIMatrix44 &m);
    const VIVect3 &Location() const;
    const VIVect3 &LastLocation() const;
    void SetLocation(const VIVect3 &v);
    const VIMatrix33 &Direction() const;
    void SetDirection(const VIMatrix33 &m);
    int LinkMotifBlender(const char *name, VIMotifBlender &blender);
    int LinkMotifBlender(unsigned int id, VIMotifBlender &blender);
    void UnlinkAllMotifBlenders();
    int ParticleCount() const;
    void SetAttractor(const VIVect3 &position, float strength);
    void ClearAttractor();
    void Purge();
    VIBBox DynamicBounds() const;

    VIVect3 location;           // 0x010
    VIVect3 lastLocation;       // 0x01C
    VIMatrix33 direction;       // 0x028
    float rest;                 // 0x04C: of the last count
    VIParticleSystem *system;   // 0x050
    VIParticleDefinition *definition;   // 0x054
    VIMatrix44 space __attribute__((aligned(16)));      // 0x060
    VILList particles;          // 0x0A0
    int particleCount;          // 0x0AC
    VILList blenders;           // 0x0B0: VIMotifBlender
    VIParticleAttributes attributes;    // 0x0BC: the definition's with its motifs blended in
    int version;                // 0x390: `changed` of the definition when the attributes were made from it
    VIBBox staticBounds;        // 0x394: where the particles can come to
    VIBBox dynamicBounds;       // 0x3AC: where they are
    VIVect3 attractor;          // 0x3C4
    float attraction;           // 0x3D0
    int placed;                 // 0x3D4: it has a location
    int hasAttractor;           // 0x3D8
};

#endif
