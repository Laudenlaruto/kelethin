// VIAtmosphere::SetResources: looks up the pictures, models and sounds.
#include "vimaterial.h"
#include "viraster_class.h"
#include "viscene.h"
#include "viatmosphere.h"

extern "C" unsigned int VIHashResourceID(const char *name);

int VIAtmosphere::SetResources(VIScene &scene)
{
    int textures[2] = { -1, -1 };
    VIResourceType type;
    VIRaster *raster = scene.raster;
    VIDictionary *dictionary = scene.dictionary;
    VIMaterial *material;
    int palette;
    int count;
    int i;
    int j;
    int k;

    particles = &scene.particles;
    if (!dictionary->Find(VIHashResourceID("rain.tga"), type, textures[0]))
        return -1;
    if (!dictionary->Find(VIHashResourceID("snow.tga"), type, textures[1]))
        return -1;
    if (!dictionary->Find(VIHashResourceID("splash.tga"), type, splashTexture))
        return -1;
    if (!dictionary->Find(VIHashResourceID("Sun"), type, sun))
        return -1;
    palette = ((VISimpleSprite *)scene.Sprite(sun))->GetMaterialPal();
    count = raster->GetMaterialPalSize(palette);
    for (i = 0; i < count; i++) {
        material = raster->GetMaterialPalEntry(palette, i);
        material->SetDither(0);
        for (j = 0; j < material->layerCount; j++)
            material->SetLayerTextureLODBias(j, 1.0f);
    }
    if (!dictionary->Find(VIHashResourceID("Corona"), type, corona))
        return -1;
    palette = ((VISimpleSprite *)scene.Sprite(corona))->GetMaterialPal();
    count = raster->GetMaterialPalSize(palette);
    for (i = 0; i < count; i++) {
        material = raster->GetMaterialPalEntry(palette, i);
        material->SetDither(0);
        for (j = 0; j < material->layerCount; j++)
            material->SetLayerTextureLODBias(j, 1.0f);
    }
    if (!dictionary->Find(VIHashResourceID("Moon"), type, moon))
        return -1;
    palette = ((VISimpleSprite *)scene.Sprite(moon))->GetMaterialPal();
    count = raster->GetMaterialPalSize(palette);
    for (i = 0; i < count; i++) {
        material = raster->GetMaterialPalEntry(palette, i);
        material->SetDither(0);
        for (j = 0; j < material->layerCount; j++)
            material->SetLayerTextureLODBias(j, 1.0f);
    }
    if (!dictionary->Find(VIHashResourceID("sky"), type, planes[0]))
        return -1;
    if (!dictionary->Find(VIHashResourceID("EQOA_Skydome_360"), type, planes[1]))
        planes[1] = -1;
    for (k = 0; k < 2; k++) {
        plane = planes[1 - k];
        if (plane != -1) {
            palette = ((VISimpleSprite *)scene.Sprite(plane))->GetMaterialPal();
            count = raster->GetMaterialPalSize(palette);
            for (i = 0; i < count; i++) {
                material = raster->GetMaterialPalEntry(palette, i);
                if (material->SetZTest(0) < 0)
                    return -1;
                if (material->SetZWrite(0) < 0)
                    return -1;
                if (material->GetLayerTexture(0) != -1)
                    skyTextures[1] = material->GetLayerTexture(0);
                for (j = 0; j < material->layerCount; j++)
                    material->SetLayerTextureLODBias(j, 1.0f);
            }
        }
    }
    if (!dictionary->Find(VIHashResourceID("PS2EQSky_Sunny.tga"), type, skyTextures[0]))
        return -1;
    if (!dictionary->Find(VIHashResourceID("PS2EQSky_DarkClouds.tga"), type, skyTextures[2]))
        return -1;
    if (!dictionary->Find(VIHashResourceID("star.tga"), type, starTexture))
        return -1;
    if (!dictionary->Find(VIHashResourceID("lightning_patch.tga"), type, brightStarTexture))
        return -1;
    if (!dictionary->Find(VIHashResourceID("rain_lt"), type, rainSound))
        return -1;
    if (!dictionary->Find(VIHashResourceID("lightning_far02"), type, thunderSound))
        return -1;
    if (!dictionary->Find(VIHashResourceID("P:\\studio\\eqps2\\team\\brandon\\head.esf"), type, fireDefinition))
        fireDefinition = -1;
    if (!dictionary->Find(VIHashResourceID("P:\\studio\\eqps2\\team\\brandon\\impact.esf"), type, smokeDefinition))
        smokeDefinition = -1;
    if (fireDefinition != -1) {
        particles->ParticleDefinition(fireDefinition)->SetDeltaSpawn(7.5f);
        float lifespan = particles->ParticleDefinition(fireDefinition)->Lifespan() * 0.6f;
        particles->ParticleDefinition(fireDefinition)->SetLifespan(lifespan);
    }
    material = raster->Material(starMaterial);
    if (!material)
        return -1;
    material->SetLayerTexture(0, starTexture, *raster, *dictionary);
    material = raster->Material(brightStarMaterial);
    if (!material)
        return -1;
    material->SetLayerTexture(0, brightStarTexture, *raster, *dictionary);
    for (i = 0; i < 2; i++) {
        material = raster->Material(dropMaterials[i]);
        if (!material)
            return -1;
        material->SetLayerTexture(0, textures[i], *raster, *dictionary);
    }
    raster->Material(splashMaterial)->SetLayerTexture(0, splashTexture, *raster, *dictionary);
    active = 1;
    return 0;
}
