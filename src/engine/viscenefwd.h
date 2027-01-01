// The names and the enums that the scene, its sprites and what draws them have in common. No class is defined here, so every file can take it.
#ifndef VISCENEFWD_H
#define VISCENEFWD_H

class VIScene;
class VIWorld;
class VIZone;
class VIActor;
class VIRaster;
class VICamera;
class VIMaterial;
class VIMaterialPal;
class VICollide;
class VISoundDevice;
class VIDictionary;
class VILoader;
class VIClipStack;
class VICollRay;
class VICollSphere;
class VIPickSegment;
class VIEnvRay;
class VISceneFilter;
class VIActorFilter;
class VISceneQuery;
class VIEmitterQuery;
class VIQueryTriList;
class VIParticleSystem;
class VIParticleDefinition;
class VIParticleEmitter;
class VIHSpriteAnim;
class VIRefMap;
class VIStaticLighting;
class VITrailFx;

// VISprite::type
enum VISpriteType {
    VISPRITE_SIMPLE = 1,
    VISPRITE_POINT = 2,
    VISPRITE_SKIN = 3,
    VISPRITE_HSPRITE = 4,
    VISPRITE_CSPRITE = 5,
    VISPRITE_NAME = 6,
    VISPRITE_LOD = 7,
    VISPRITE_POINT_LIGHT = 8,
    VISPRITE_SOUND = 9,
    VISPRITE_PARTICLE = 10,
    VISPRITE_GROUP = 11,
    VISPRITE_STREAM_AUDIO = 12,
    VISPRITE_FLORA = 13,
    VISPRITE_EFFECT_VOLUME = 14
};

// How an animation goes on, and VIHSpritePlay::type.
enum VIPlaybackType { VIPLAYBACK_LOOP, VIPLAYBACK_ONCE, VIPLAYBACK_FROZEN, VIPLAYBACK_STOPPED };

enum VIPointType { VIPOINT_0 };

#endif
