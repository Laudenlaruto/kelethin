// VIParticleSystem: making a definition, and clearing.
#define VIPARTICLEDEFINITION_CTOR
#include "viparticlesystem.h"
#include "vimaterial.h"
#include "viraster_class.h"

#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
#endif

class VIRaster;

int VIParticleSystem::Clear(VIDictionary &dictionary)
{
    for (VIParticleEmitter *emitter = (VIParticleEmitter *)emitters.head; emitter->next; emitter = (VIParticleEmitter *)emitter->next) {
        if (emitter->system) {
            emitter->particles.Init();
            emitter->particleCount = 0;
            emitter->system = 0;
            emitter->definition = 0;
        }
    }
    emitters.Init();
    unused.Init();
    for (int i = 0; i < particleCount; i++)
        unused.AddTail(&particles[i]);
    ReleaseAllParticleDefinitions(dictionary);
    if (particles) {
        delete[] particles;
        particles = 0;
    }
    particleCount = 0;
    return 0;
}

int VIParticleSystem::CreateParticleDefinition(int use)
{
    VIParticleDefinition *definition = new VIParticleDefinition;
    if (!definition)
        return -1;
    if (definition->Create(*raster) < 0) {
        delete definition;
        return -1;
    }
    if (use) {
        definition->AddUser();
    }
    return definitions.Add(definition);
}

int VIParticleDefinition::Destroy(VIRaster &fromRaster, VIDictionary &dictionary)
{
    if (material != -1) {
        fromRaster.Material(material)->SetLayerTexture(0, -1, fromRaster, dictionary);
        fromRaster.ReleaseMaterial(material, dictionary);
    }
    while (VIParticleMotif *motif = FirstMotif())
        DestroyMotif(motif);
    return 0;
}

int VIParticleSystem::ReleaseParticleDefinition(int index, VIDictionary &dictionary)
{
    VIParticleDefinition *definition = definitions[index];
    if (definition->Release() <= 0) {
        if (definition->HasId())
            dictionary.Remove(*definition);
        definition->Destroy(*raster, dictionary);
        delete definition;
        if (definitions.Erase(index) < 0)
            return -1;
    }
    return 0;
}
