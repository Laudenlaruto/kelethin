// VIParticleSprite: a sprite that is a VIParticleEmitter.
#ifndef VIPARTICLESPRITE_H
#define VIPARTICLESPRITE_H

#include "visprite.h"
#include "viparticlesystem.h"

class VIParticleSprite : public VISprite {
public:
    VIParticleSprite();
    virtual ~VIParticleSprite();
    virtual int GetInstType(VIScene &scene) const;
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int pass);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    int Create(int newDefinition, VIScene &scene);
    VIParticleDefinition *ParticleDefinition();
    VIParticleEmitter &ParticleEmitter();

    int definition;             // 0x040: -1 for none
    VIParticleEmitter emitter __attribute__((aligned(16)));     // 0x050
    int moves;                  // 0x430: the space of the particles, not the place where they begin
};

#endif
