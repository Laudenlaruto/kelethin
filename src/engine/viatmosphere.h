// VIAtmosphere: the sky, the stars and the weather (srs/VIAtmosphere). What its own files need of the raster and so on is in viatmosphere_render.h.
#ifndef VIATMOSPHERE_H
#define VIATMOSPHERE_H

#include "../ptrint.h"
#include "viscenefwd.h"
#include "vimath.h"
#include "vicolor.h"
#include "vilist.h"
#include "viparticlesystem.h"

extern "C" int rand(void);

class VIAtmosphere {
public:
    struct DROP {
        VIVect3 position;       // 0x00
        VIColor32F color;       // 0x0C
        float floor;            // 0x1C
        int onWater;            // 0x20
    };
    struct FIREBALL : public VILNode {
        VIVect3 from;           // 0x010
        VIVect3 to;             // 0x01C
        float progress;         // 0x028
        float speed;            // 0x02C
        int landed;             // 0x030
        VIParticleEmitter fire __attribute__((aligned(16)));    // 0x040
        VIParticleEmitter smoke;    // 0x420
    };

    struct SPLASH : public VILNode {
        VIVect3 position;       // 0x010
        float light;            // 0x01C
        int frame;              // 0x020: of 4
    };
    enum WXTYPE { WX_CLEAR };
    enum SKYTYPE { SKY_0, SKY_1, SKY_2 };

    float ThunderVolume(float volume) const { float v = (1.0f - distance) * volume; v *= (1.0f - effectMix) * intensity; return v; }
    float RainVolume(float volume) const { return volume * ((1.0f - effectMix) * 0.5f); }
    float Quiet() const { return 1.0f - intensity; }

    VIAtmosphere();
    int Init(long time, VIRaster &raster, int unused);
    void Clear(VIScene &scene);
    int SetResources(VIScene &scene);
    int SetSkyColor(VIScene &scene, const VIColor32 &color);
    void Update(VIScene &scene, VICamera &camera, long now, float hour, float part);
    void RenderSky(VIScene &scene, VICamera &camera);
    void RenderWeather(VIScene &scene, VICamera &camera);
    void ProcessWeather(VIScene &scene, VICamera &camera);
    void ProcessTransitions(VIScene &scene, float hour, float volume);
    void RecomputeLightningPatches();
    int GetLightning(float *light);
    void RenderStars(VIScene &scene, VICamera &camera);
    void RenderSplashes(VIScene &scene, VICamera &camera);
    void ProcessLavastorm(VIScene &scene, VICamera &camera);
    ~VIAtmosphere();
    int SetWeather(WXTYPE type, bool now);
    int SetPlaneOfSky(int index);
    int SetDefaultSky(SKYTYPE type, bool now);
    float GetOvercastInterp();
    float EffectMix() const;
    void SetEffectMix(float value);
#ifdef VIATMOSPHERE_INTENSITY   // viscene_timeofday.cpp, where retail expands it
    float Intensity() const { return intensity; }
#else
    float Intensity() const;
#endif
    void SetIntensity(float value);
    float LavastormIntensity() const;
    void SetLavastormIntensity(float intensity);
    float ParticleScale() const;
    void SetParticleScale(float value);
    void ResetLightning();
    void AddSplash(VIVect3 &at);
    void ClearAllSplashes();
    void ClearAllFireballs();

    VIParticleSystem *particles;    // 0x0000
    float boxSize;              // 0x0004: the drops are in a cube round the camera
    int dropCapacity;           // 0x0008
    DROP *drops;                // 0x000C
    float particleScale;        // 0x0010
    VILList splashes;           // 0x0014
    int splashCount;            // 0x0020
    VILList freeSplashes;       // 0x0024
    SPLASH *splashPool;          // 0x0030
    int splashTexture;          // 0x0034
    ptrint splashMaterial;      // 0x0038
    VIVect3 dropOffset;         // 0x003C
    float intensity;            // 0x0048
    float lavastormIntensity;   // 0x004C
    VIVect3 turbulence[2];      // 0x0050
    VIVect3 falling[2];         // 0x0068
    float effectMix;            // 0x0080
    float phase;                // 0x0084
    float dropSizes[2];         // 0x0088: of the second kind and of the first
    float narrower[2];          // 0x0090: how much less when the camera looks up or down
    float lower[2];             // 0x0098
    ptrint dropMaterials[2];    // 0x00A0
    VIVect3 noise[64];          // 0x00A8
    float fallSpeeds[64];       // 0x03A8
    float time;                 // 0x04A8
    float frameSeconds[8];      // 0x04AC
    int active;                 // 0x04CC
    int skyTextures[3];         // 0x04D0
    ptrint starMaterial;        // 0x04DC
    int plane;                  // 0x04E0: one of the next two
    int planes[2];              // 0x04E4
    int sun;                    // 0x04EC
    int corona;                 // 0x04F0
    int moon;                   // 0x04F4
    int unknown4F8[2];
    VIMatrix44 sunMatrix __attribute__((aligned(16)));  // 0x0500: these three are members of their own: the destructor takes them one by one
    VIMatrix44 coronaMatrix;       // 0x0540
    VIMatrix44 moonMatrix;       // 0x0580
    float coronaScale;             // 0x05C0
    int sunShown;               // 0x05C4
    long currentTime;              // 0x05C8
    long lastTime;           // 0x05D0
    int unknown5D8[2];
    int unknown5E0[3];
    int stormy;                 // 0x05EC
    int nextStormy;             // 0x05F0
    int skyTexture;             // 0x05F4
    int nextSkyTexture;         // 0x05F8
    WXTYPE weather;              // 0x05FC
    WXTYPE nextWeather;          // 0x0600
    WXTYPE wantedWeather;        // 0x0604
    float blend;                // 0x0608: 0 when nothing changes
    SKYTYPE sky;                 // 0x060C
    SKYTYPE nextSky;             // 0x0610
    SKYTYPE wantedSky;           // 0x0614
    int planeOfSky;             // 0x0618
    float starLight;            // 0x061C
#if defined(VIATMOSPHERE_STARS) && !defined(FAYDARK_PC)     // viatmosphere_init.cpp: as numbers, or its loop counts in another way. The layout is the same
    float stars[128][4];        // 0x0620
#else
    VIVect4 stars[128];         // 0x0620: w: the size
#endif
    signed char starPhases[128];    // 0x0E20
    float twinkles[32];         // 0x0EA0
    int starTexture;            // 0x0F20
    float twinkle;              // 0x0F24
    float shootingDelay;        // 0x0F28
    float shooting;             // 0x0F2C: 0 to 1
    VIVect3 shootingFrom;       // 0x0F30
    VIVect3 shootingTo;         // 0x0F3C
    float brightStarLight;      // 0x0F48
    int brightStarTexture;      // 0x0F4C
    ptrint brightStarMaterial;  // 0x0F50
    int unknownF54[3];
    VIVect4 brightStars[32];    // 0x0F60: w: the size. 14 are used; RecomputeLightningPatches() places them
    VILList fireballs;          // 0x1160
    int fireballCount;          // 0x116C
    VILList freeFireballs;      // 0x1170
    FIREBALL *fireballPool;     // 0x117C
    int fireDefinition;         // 0x1180
    int smokeDefinition;        // 0x1184
    int rainSound;              // 0x1188
    int thunderSound;           // 0x118C
    int rain[2];                // 0x1190: left and right
    float thunderDelay;         // 0x1198
    float flashDelay;           // 0x119C
    float flash;                // 0x11A0
    float unknown11A4;
    float distance;             // 0x11A8: of the thunderstorm
};

#endif
