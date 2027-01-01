// VIAtmosphere::Init: the drops, the stars, the splashes and the fireballs.
#define VIMATRIX44_CTOR
#define VIVECT4_PROJECT
#define VIATMOSPHERE_STARS
#include "vimaterial.h"
#include "viraster_class.h"
#include "viscene.h"
#include "viatmosphere.h"

#define PI 3.14159265f

extern unsigned char sRainParticleDist[][3];
extern unsigned char mStarParticleDist[][3];

struct SPLASH : public VILNode {
    VIVect3 position;           // 0x10
    float size;                 // 0x1C
    int age;                    // 0x20
};

// between -1 and 1
static inline float RandomSigned()
{
    return ((float)rand() - (float)rand()) * (1.0f / 2147483648.0f);
}

static inline void SetColor(VIColor32F &color, float r, float g, float b, float a)
{
    color.r = r;
    color.g = g;
    color.b = b;
    color.a = a;
}

int VIAtmosphere::Init(long time, VIRaster &raster, int unused)
{
    int i;
    dropCapacity = 200;
    currentTime = time;
    lastTime = time;
    boxSize = 10.0f;
    for (i = 0; i < 8; i++)
        frameSeconds[i] = 1.0f / 30.0f;
    dropOffset.Set(0.0f, 0.0f, 0.0f);
    SetEffectMix(0.0f);
    SetIntensity(0.0f);
    lavastormIntensity = 0.0f;
    SetLavastormIntensity(0.0f);
    sunShown = 1;
    dropSizes[0] = 0.1f;
    particleScale = 1.0f;
    sky = SKY_1;
    nextSky = SKY_1;
    starLight = 1.0f;
    wantedSky = SKY_1;
    dropSizes[1] = 0.1f;
    coronaScale = 1.0f;
    phase = 0.0f;
    currentTime = 0;
    effectMix = 0.0f;
    plane = -1;
    unknown5E0[0] = -1;
    unknown5E0[1] = -1;
    unknown5E0[2] = -1;
    stormy = 0;
    nextStormy = 0;
    skyTexture = -1;
    nextSkyTexture = -1;
    blend = 0.0f;
    weather = WX_CLEAR;
    nextWeather = WX_CLEAR;
    wantedWeather = WX_CLEAR;
    sun = -1;
    corona = -1;
    moon = -1;
    starTexture = -1;
    starMaterial = -1;
    brightStarMaterial = -1;
    twinkle = 0.0f;
    shootingDelay = 0.0f;
    shooting = 0.0f;
    drops = 0;
    splashPool = 0;
    fireballPool = 0;
    rainSound = -1;
    rain[0] = -1;
    rain[1] = -1;
    thunderDelay = 0.0f;
    flashDelay = 0.0f;
    flash = 0.0f;
    planeOfSky = 0;
    drops = new DROP[dropCapacity];
    for (i = 0; i < 64; i++) {
        float angle = i * (2.0f * PI) / 64.0f * 2.0f;
        noise[i].x = sinf(angle);
        noise[i].y = cosf(angle);
        noise[i].z = cosf(angle);
        fallSpeeds[i] = (rand() * 131 & 0xFF) / 255.0f + 1.0f;
    }
    VIMaterial *material;
    for (i = 0; i < 2; i++) {
        dropMaterials[i] = raster.CreateMaterial(0);
        if (dropMaterials[i] < 0)
            return -1;
        material = raster.Material(dropMaterials[i]);
        material->Init(1);
        material->SetLayerFillType(0, VIMATERIALFILL_SOLID);
        material->SetLayerModulate(0, 1);
        material->SetLayerBlendMode(0, VIALPHABLEND_3);
        material->SetZWrite(0);
        material->SetZTest(1);
        material->SetDither(0);
    }
    splashMaterial = raster.CreateMaterial(0);
    if (splashMaterial < 0)
        return -1;
    material = raster.Material(splashMaterial);
    material->Init(1);
    material->SetLayerFillType(0, VIMATERIALFILL_SOLID);
    material->SetLayerModulate(0, 1);
    material->SetLayerBlendMode(0, VIALPHABLEND_1);
    material->SetZWrite(0);
    material->SetZTest(1);
    material->SetDither(0);
    starMaterial = raster.CreateMaterial(0);
    if (starMaterial < 0)
        return -1;
    material = raster.Material(starMaterial);
    material->Init(1);
    material->SetLayerFillType(0, VIMATERIALFILL_SOLID);
    material->SetLayerModulate(0, 1);
    material->SetLayerBlendMode(0, VIALPHABLEND_1);
    material->SetLayerTextureLODBias(0, 1.0f);
    material->SetZWrite(0);
    material->SetZTest(0);
    material->SetDither(0);
    brightStarMaterial = raster.CreateMaterial(0);
    if (brightStarMaterial < 0)
        return -1;
    material = raster.Material(brightStarMaterial);
    material->Init(1);
    material->SetLayerFillType(0, VIMATERIALFILL_SOLID);
    material->SetLayerModulate(0, 1);
    material->SetLayerBlendMode(0, VIALPHABLEND_1);
    material->SetLayerTextureLODBias(0, 1.0f);
    material->SetZWrite(0);
    material->SetZTest(0);
    material->SetDither(0);
    for (i = 0; i < dropCapacity; i++) {
        float light = RandomSigned() * 0.08f + 0.1f;
        float x = sRainParticleDist[i][0] / 255.0f;
        float y = sRainParticleDist[i][1] / 255.0f;
        float z = sRainParticleDist[i][2] / 255.0f;
        drops[i].position.x = x * boxSize - boxSize * 0.5f;
        drops[i].position.y = y * boxSize - boxSize * 0.5f;
        drops[i].position.z = z * boxSize - boxSize * 0.5f;
        SetColor(drops[i].color, 1.0f, 1.0f, 1.0f, light);
        drops[i].onWater = 0;
    }
    for (i = 0; i < 128; i++) {
        VIMatrix44 rotation;
        rotation.RotateHPR(VIVect3((128 - mStarParticleDist[i][0]) * 2.3f * (PI / 128.0f),
                                   (128 - mStarParticleDist[i][1]) * PI * (0.98f / 256.0f),
                                   (128 - mStarParticleDist[i][2]) * PI * (0.98f / 256.0f)));
        rotation.Mul(VIVect4(0.0f, 100.0f, 0.0f, 1.0f), *(VIVect4 *)&stars[i]);
        stars[i][3] = (rand() / 131 & 0xFF) / 255.0f * 0.5f + 0.3f;
        starPhases[i] = rand() / 131 & 0x1F;
    }
    for (i = 0; i < 32; i++)
        twinkles[i] = (sinf(i / 16.0f * PI) * 0.5f + 0.5f) * 0.4f + 0.5f;
    splashPool = new SPLASH[dropCapacity];
    splashCount = 0;
    splashes.Init();
    freeSplashes.Init();
    for (i = 0; i < dropCapacity; i++)
        freeSplashes.AddTail(&((SPLASH *)splashPool)[i]);
    fireballPool = new FIREBALL[32];
    fireballCount = 0;
    fireballs.Init();
    freeFireballs.Init();
    for (i = 0; i < 32; i++)
        freeFireballs.AddTail(&fireballPool[i]);
    dropSizes[0] = 0.095f;
    lower[0] = 0.8f;
    narrower[0] = 0.0f;
    turbulence[0].Set(0.0025f, 0.008f, 0.0025f);
    falling[0].Set(0.0f, -0.21042f, 0.0f);
    dropSizes[1] = 0.05f;
    narrower[1] = 0.0f;
    lower[1] = 0.0f;
    turbulence[1].Set(0.0106f, 0.01723f, 0.0106f);
    falling[1].Set(0.0f, -0.02199f, 0.0f);
    return 0;
}
