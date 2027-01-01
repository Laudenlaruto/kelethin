// VIESFParse. What it fills in is in viscene.h, vicsprite.h and so on.
#ifndef VIESFPARSE_H
#define VIESFPARSE_H

#include "../ptrint.h"
#include "vicontainers.h"
#include "vimap.h"
#include "vimath.h"
#include "vicolor.h"
#include "vidictionary.h"
#include "viobjfile.h"
#include "viscene.h"
#include "vicsprite.h"
#include "viparticlesprite.h"
#include "vieffectvolume.h"
#include "vicamera.h"
#include "vimaterial.h"
#include "viprimbuffer.h"
#include "viraster_class.h"
#include "visurface.h"
#include "visounddevice.h"
#include "vicollide.h"

class VIResourceDir {
public:
    VIArray<VIResourceElem> elements;   // 0x00
};

struct VIAdpcmInfo {
    int channels;               // 0x00
    int blocks;                 // 0x04
    int rate;                   // 0x08
    float volume;               // 0x0C
    float pitch;                // 0x10
    int loop;                   // 0x14
};

class VIESFParse {
public:
    VIESFParse();
    int Parse(const char *name, VIScene &scene);
    int Parse(VIObjFile &input, VIScene &scene);
    int ParseZoneResource(VIObjFile &input, int index, VIScene &scene);
    int ParseSprite(const char *name, VIScene &scene);
    int ParseSound(const char *name, VIScene &scene);
    int ParseWorld(const char *name, int justBase, VIScene &scene);
    int ParseResourceFile(const char *name, int skip, VIScene &scene, VIResourceDir &directory);
    int ParseObject();
    int ParseSprite();
    int ParseSound();
    int ParsePrimBuffer();
    int ParsePrimBufferObjV0();
    int ParseSkinPrimBuffer();
    int ParseSkinPrimBufferObjV0();
    int ParseFloraPrimBuffer();
    int ParseCollBuffer();
    int ParseColorBuffer();
    int ParseSurfaces(VIArray<int> &array);
    int ParseSurfaceObj();
    int ParseMaterialPalObj();
    ptrint ParseMaterial();
    int ParseMaterial(VIMaterial *material);
    int ParseSimpleSpriteObj();
    int ParseHSpriteObj();
    int ParseHSpriteHierarchy(VIHSprite &sprite);
    int ParseHSpriteTriggers(VIHSprite &sprite);
    int ParseHSpriteAttachments(VIHSprite &sprite);
    int ParseHSpriteAnimArray();
    int ParseHSpriteAnimObj();
    int ParseAdpcmObj();
    int ParseXmObj();
    int ParseRefMap();
    int ParseCSpriteObj();
    int ParseCSpriteSkinList(VICSprite &sprite);
    int ParseCSpritePlayList(VICSprite &sprite);
    int ParseCSpriteNodeIDList(VICSprite &sprite);
    int ParseCSpriteASlotList(VICSprite &sprite);
    int ParseCSpriteTSlotList(VICSprite &sprite);
    int ParseCSpriteContSound(VICSprite &sprite);
    int ParseCSpritePartDefinitions();
    int ParseCSpritePartEmitters(VICSprite &sprite);
    int ParseZoneResource();
    int ParseZoneBaseObj();
    int ParseZoneTree(VIZoneTree &tree);
    int ParseZonePreTranslations(VIZone &zone);
    int ParseZoneRooms(VIZone &zone);
    int ParseZoneRoom(VIZoneRoom &room);
    int ParseZoneRoomActorsObj();
    ptrint ParseZoneActor();
    int ParseZoneRoomStaticLightingsObj();
    int ParseZoneStaticTable(VIArray<VIZoneStaticTableElem> &table);
    int ParseZoneFloraSpriteArray(VIZoneRadialFlora &flora);
    int ParseZoneFloraSets(VIZoneRadialFlora &flora);
    int ParseWorldObj(int justBase);
    int ParseWorldZones(VIWorld &world);
    int ParseWorldBase(VIWorld &world);
    int ParseWorldBaseHeader(VIWorld &world);
    int ParseWorldZoneProxies(VIWorld &world);
    int ParseWorldTree(VIWorldTree &tree);
    ptrint ParseActorObj();
    int ParseResourceDirObj(int skip, VIResourceDir &directory);
    int ParseResourceTable(VIArray<VIResourceElem> &table);
    int ParseFontObj();
    int ParseLODSpriteObj();
    int ParseLODSpriteSpriteArray();
    int ParseLODSpriteLevels(VILODSprite &sprite);
    int ParseSkinLODSpriteObj();
    int ParseSkinLODSpriteLevels(VILODSprite &sprite);
    int ParseGroupSpriteObj();
    int ParseGroupSpriteMembers(VIGroupSprite &sprite);
    int ParsePointLightObj();
    int ParseSoundSpriteObj();
    int ParseParticleSpriteObj();
    int ParsePointSpriteObj();
    int ParseStreamAudioSpriteObj();
    int ParseFloraSpriteObj();
    int ParseEffectVolumeSpriteObj();
    int ParseParticleDefinitionObj();
    int ParseParticleDefinition(VIObjFile &from, VIParticleDefinition &definition);
    int ParseSpellEffectObj();
    int ParseStaticLightingObj(VIArray<ptrint> &array);
    int ParseSubSprite();
    int ParseSimpleSubSpriteObj();
    int ParseSkinSubSpriteObj();
    int Convert32(VIPixelStore &store, unsigned char *from, unsigned char *to, int count);
    int Convert24(VIPixelStore &store, unsigned char *from, unsigned char *to, int count);
    int Convert16(VIPixelStore &store, unsigned char *from, unsigned char *to, int count);
    int Convert4(VIPixelStore &store, unsigned char *from, unsigned char *to, int count);
    int AdpcmToPcm(void *from, int size, void *to);
    ~VIESFParse();
    int SetPermResource(int index);
    void SetProgressCallback(void (*callback)(void *), void *data);
    int ParseParticleDefinition();
    int ParseSurfaceArray();
    int ParseSurfaceArrayObj();
    int ParseSurface();
    int ParseMaterialPal();
    int ParseHSpriteSpriteArray();
    int ParseHSpriteAnim();
    int ParseCSpriteSpriteArray();
    int ParseZoneResources();
    int ParseZoneBase(unsigned long id);
    int ParseZoneActors();
    int ParseZoneRoomActors();
    int ParseZoneStaticLightings();
    int ParseZoneRoomStaticLightings();
    int ParseStaticLighting(VIArray<ptrint> &array);
    int ParseZoneFlora();
    int ParseWorld(int index);
    int ParseWorldRegions(VIWorld &world);
    ptrint ParseActor();
    int ParseResourceDir(int index, VIResourceDir &directory);
    int ParseSoundArray();
    int ParseSkinLODSpriteSpriteArray();
    int ParseGroupSpriteSpriteArray();
    int Convert8(VIPixelStore &store, unsigned char *from, unsigned char *to, int count);

    int hold;                   // 0x00
    void (*progress)(void *);   // 0x04
    void *progressData;         // 0x08
    VIRaster *raster;           // 0x0C
    VISoundDevice *sound;       // 0x10
    VICollide *collide;         // 0x14
    VIScene *scene;             // 0x18
    VIZone *zone;               // 0x1C, or the world
    VIDictionary *dictionary;   // 0x20
    VIObjFile *file;            // 0x24
    VIColor32 palette[256];     // 0x28
};

#endif
