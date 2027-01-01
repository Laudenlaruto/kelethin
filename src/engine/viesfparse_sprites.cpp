// VIESFParse: the sprites, surfaces and zones of a scene file.
#define VIPLANE_CTOR
#include "viesfparse.h"
#include "viesfparse_inline.h"

int VIESFParse::ParseObject()
{
    unsigned short type;
    unsigned short version;
    if (progress)
        progress(progressData);
    if (file->ReadBegin(type, version) < 0)
        return -1;
    switch (type) {
    case 0x2000:
        if (ParseSimpleSpriteObj() < 0)
            return -1;
        break;
    case 0x2200:
        if (ParseHSpriteObj() < 0)
            return -1;
        break;
    case 0x2700:
        if (ParseCSpriteObj() < 0)
            return -1;
        break;
    case 0x2600:
        if (ParseHSpriteAnimObj() < 0)
            return -1;
        break;
    case 0x2A00:
        if (ParseLODSpriteObj() < 0)
            return -1;
        break;
    case 0x2B00:
        if (ParsePointLightObj() < 0)
            return -1;
        break;
    case 0xB100:
        if (ParseSoundSpriteObj() < 0)
            return -1;
        break;
    case 0xC100:
        if (ParseParticleSpriteObj() < 0)
            return -1;
        break;
    case 0x2C00:
        if (ParseGroupSpriteObj() < 0)
            return -1;
        break;
    case 0x2D00:
        if (ParsePointSpriteObj() < 0)
            return -1;
        break;
    case 0x2E00:
        if (ParseStreamAudioSpriteObj() < 0)
            return -1;
        break;
    case 0x2F00:
        if (ParseFloraSpriteObj() < 0)
            return -1;
        break;
    case 0xC300:
        if (ParseEffectVolumeSpriteObj() < 0)
            return -1;
        break;
    case 0x6000:
        if (ParseActorObj() < 0)
            return -1;
        break;
    case 0x1001:
        if (ParseSurfaceArrayObj() < 0)
            return -1;
        break;
    case 0x1000:
        if (ParseSurfaceObj() < 0)
            return -1;
        break;
    case 0x7000:
        if (ParseFontObj() < 0)
            return -1;
        break;
    case 0x1110:
        if (ParseMaterialPalObj() < 0)
            return -1;
        break;
    case 0xB000:
        if (ParseAdpcmObj() < 0)
            return -1;
        break;
    case 0xC000:
        if (ParseParticleDefinitionObj() < 0)
            return -1;
        break;
    case 0xB030:
        if (ParseXmObj() < 0)
            return -1;
        break;
    case 0xC200:
        if (ParseSpellEffectObj() < 0)
            return -1;
        break;
    case 0xA000: {
        VIResourceDir directory;
        if (ParseResourceDirObj(0, directory) < 0)
            return -1;
        return 0;
    }
    case 0x8000:
        if (ParseWorldObj(0) < 0)
            return -1;
        break;
    default:
        if (file->ReadEnd() < 0)
            return -1;
        break;
    }
    return 0;
}

int VIESFParse::ParseSurfaceObj()
{
    int width;
    int height;
    int depth;
    int levels;
    int colors;
    int bytes;
    int count;
    VIPixelStore store;
    int stride;
    unsigned char *to;
    int index;
    unsigned int id;
    VIResourceType resource;
    unsigned char line[2048];
    if (!raster) {
        file->ReadEnd();
        return 0;
    }
    if (progress)
        progress(progressData);
    file->Read(id);
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_SURFACE)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = raster->CreateSurface(hold);
    if (index < 0)
        return -1;
    VISurface *surface = raster->Surface(index);
    if (id && dictionary->Add(*surface, id, VIRESOURCE_SURFACE, index) < 0)
        return -1;
    file->Read(width);
    file->Read(height);
    file->Read(depth);
    file->Read(levels);
    if (surface->Init(*raster, width, height, (VIBitDepth)depth, levels) < 0)
        return -1;
    if (depth == 0 || depth == 1) {
        file->Read(colors);
        if (file->Read((unsigned char *)palette, colors * 4) < 0)
            return -1;
        if (surface->numColors) {
            if (surface->LockPalette(count, store, &to) < 0)
                return -1;
            if (Convert32(store, (unsigned char *)palette, to, colors < count ? colors : count) < 0)
                return -1;
            if (surface->UnlockPalette() < 0)
                return -1;
        }
    }
    for (int level = 0; level < levels && level < surface->numLevels; level++) {
        if (surface->LockMipLevel(level, stride, store, &to) < 0)
            return -1;
        file->Read(bytes);
        for (int row = 0; row < height; row++) {
            if (file->Read(line, bytes) < 0)
                return -1;
            switch (depth) {
            case 0:
                if (Convert4(store, line, to, width) < 0)
                    return -1;
                break;
            case 1:
                if (Convert8(store, line, to, width) < 0)
                    return -1;
                break;
            case 2:
                if (Convert16(store, line, to, width) < 0)
                    return -1;
                break;
            case 3:
                if (Convert24(store, line, to, width) < 0)
                    return -1;
                break;
            case 4:
                if (Convert32(store, line, to, width) < 0)
                    return -1;
                break;
            default:
                return -1;
            }
            to += stride;
        }
        if (surface->UnlockMipLevel(level) < 0)
            return -1;
        width = (width >> 1) < 1 ? 1 : width >> 1;
        height = (height >> 1) < 1 ? 1 : height >> 1;
    }
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}

int VIESFParse::ParseMaterialPalObj()
{
    unsigned short type;
    unsigned short version;
    unsigned int id;
    VIResourceType resource;
    int index;
    int i;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1111)
        return -1;
    file->Read(id);
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_PALETTE)
            return -1;
        file->ReadEnd();
        return index;
    }
    if (file->ObjectVersion()) {
        if (ParseSurfaceArray() < 0)
            return -1;
    }
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1101)
        return -1;
    int count = file->NumSubObjects();
    index = raster->CreateMaterialPal(count, hold);
    if (index < 0)
        return -1;
    VIResource *palette = (VIResource *)raster->MaterialPal(index);
    if (id && dictionary->Add(*palette, id, VIRESOURCE_PALETTE, index) < 0)
        return -1;
    for (i = 0; i < count; i++) {
        file->ReadBegin(type, version);
        if (type != 0x1100)
            return -1;
        VIMaterial *material = raster->GetMaterialPalEntry(index, i);
        if (!material)
            return -1;
        if (ParseMaterial(material) < 0)
            return -1;
    }
    if (file->ReadEnd() < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}

int VIESFParse::ParseHSpriteObj()
{
    unsigned short type;
    unsigned short version;
    int index;
    VIBBox box;
    unsigned int id;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    file->Read(id);
    file->Read(box.min.x);
    file->Read(box.min.y);
    file->Read(box.min.z);
    file->Read(box.max.x);
    file->Read(box.max.y);
    file->Read(box.max.z);
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_HSPRITE)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_HSPRITE, hold);
    if (index < 0)
        return -1;
    VIHSprite *sprite = (VIHSprite *)scene->Sprite(index);
    if (sprite->Init() < 0)
        return -1;
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_HSPRITE, index) < 0)
        return -1;
    sprite->bounds = box;
    sprite->sphere.Init(box);
    if (raster) {
        if (file->ObjectVersion() == 0) {
            if (ParseSurfaceArray() < 0)
                return -1;
        }
        if (ParseMaterialPal() < 0)
            return -1;
    } else {
        if (file->ObjectVersion() == 0) {
            file->ReadBegin(type, version);
            file->ReadEnd();
        }
        file->ReadBegin(type, version);
        file->ReadEnd();
    }
    if (ParseHSpriteSpriteArray() < 0)
        return -1;
    if (ParseHSpriteHierarchy(*sprite) < 0)
        return -1;
    sprite->refMap = ParseRefMap();
    if (sprite->refMap < 0)
        return -1;
    if (scene->ShareRefMap(sprite->refMap) < 0)
        return -1;
    if (file->ObjectVersion() >= 2) {
        if (ParseHSpriteTriggers(*sprite) < 0)
            return -1;
    }
    if (ParseHSpriteAttachments(*sprite) < 0)
        return -1;
    sprite->animation = ParseHSpriteAnim();
    if (sprite->animation < 0)
        return -1;
    if (scene->ShareAnimation(sprite->animation) < 0)
        return -1;
    if (sprite->AddPlay(sprite->animation, *scene) < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseCSpritePlayList(VICSprite &sprite)
{
    unsigned short type;
    unsigned short version;
    int value;
    int count;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2910)
        return -1;
    file->Read(count);
    for (int i = 0; i < count; i++) {
        int animation[2];
        float speed;
        unsigned int animationID[2];
        int sounds[2];
        unsigned int soundID[2];
        float volume[2];
        float pitch[2];
        animationID[0] = animationID[1] = 0;
        soundID[0] = soundID[1] = 0;
        volume[0] = volume[1] = 1.0f;
        pitch[0] = pitch[1] = 0.0f;
        file->Read(animationID[0]);
        if (version)
            file->Read(animationID[1]);
        file->Read(value);
        int slot = value;
        file->Read(speed);
        file->Read(value);
        int kind = value;
        if (version >= 2) {
            file->Read(soundID[0]);
            file->Read(volume[0]);
            if (version >= 3)
                file->Read(pitch[0]);
            file->Read(soundID[1]);
            file->Read(volume[1]);
            if (version >= 3)
                file->Read(pitch[1]);
        }
        animation[0] = animation[1] = -1;
        if (animationID[0] && !dictionary->FindTyped(animationID[0], VIRESOURCE_ANIMATION, animation[0]))
            return -1;
        if (animationID[1] && !dictionary->FindTyped(animationID[1], VIRESOURCE_ANIMATION, animation[1]))
            return -1;
        sounds[0] = sounds[1] = -1;
        if (sound) {
            if (soundID[0] && !dictionary->FindTyped(soundID[0], VIRESOURCE_SOUND, sounds[0]))
                return -1;
            if (soundID[1] && !dictionary->FindTyped(soundID[1], VIRESOURCE_SOUND, sounds[1]))
                return -1;
        }
        sprite.animations[slot].animation[0] = animation[0];
        sprite.animations[slot].animation[1] = animation[1];
        sprite.animations[slot].speed = speed;
        sprite.animations[slot].type = (VIPlaybackType)kind;
        sprite.animations[slot].sound[0] = sounds[0];
        sprite.animations[slot].sound[1] = sounds[1];
        sprite.animations[slot].f20[0] = volume[0];
        sprite.animations[slot].f20[1] = volume[1];
        sprite.animations[slot].f28[0] = pitch[0];
        sprite.animations[slot].f28[1] = pitch[1];
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseLODSpriteObj()
{
    unsigned short type;
    unsigned short version;
    int index;
    VIBBox box;
    unsigned int id;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2A10)
        return -1;
    file->Read(id);
    file->Read(box.min.x);
    file->Read(box.min.y);
    file->Read(box.min.z);
    file->Read(box.max.x);
    file->Read(box.max.y);
    file->Read(box.max.z);
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_LODSPRITE)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_LOD, hold);
    if (index < 0)
        return -1;
    VILODSprite *sprite = (VILODSprite *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_LODSPRITE, index) < 0)
        return -1;
    sprite->bounds = box;
    sprite->sphere.Init(box);
    if (file->ObjectVersion() == 0) {
        if (raster) {
            if (ParseMaterialPal() < 0)
                return -1;
        } else {
            file->ReadBegin(type, version);
            file->ReadEnd();
        }
    }
    if (ParseLODSpriteSpriteArray() < 0)
        return -1;
    if (ParseLODSpriteLevels(*sprite) < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseSoundSpriteObj()
{
    unsigned short type;
    unsigned short version;
    int id;
    int index;
    float radius;
    float volume;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    file->Read(id);
    if (version) {
        file->Read(radius);
        file->Read(volume);
    } else {
        radius = 1.0f;
        volume = 1.0f;
    }
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_SOUNDSPRITE)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_SOUND, hold);
    if (index < 0)
        return -1;
    VISoundSprite *sprite = (VISoundSprite *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_SOUNDSPRITE, index) < 0)
        return -1;
    sprite->SetRadius(radius);
    sprite->volume = volume;
    if (sound) {
        sprite->sound = ParseSound();
        if (sprite->sound < 0)
            return -1;
        sound->ShareSound(sprite->sound);
    } else {
        if (file->ReadBegin(type, version) < 0)
            return -1;
        if (file->ReadEnd() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseParticleSpriteObj()
{
    unsigned short type;
    unsigned short version;
    int id;
    int index;
    int flags;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    file->Read(id);
    if (version)
        file->Read(flags);
    else
        flags = 0;
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_PARTICLESPRITE)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_PARTICLE, hold);
    if (index < 0)
        return -1;
    VIParticleSprite *sprite = (VIParticleSprite *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_PARTICLESPRITE, index) < 0)
        return -1;
    sprite->SetRadius(1.0f);
    sprite->moves = flags;
    VIParticleSystem *particles = &scene->particles;
    if (particles && raster) {
        sprite->definition = ParseParticleDefinition();
        if (sprite->definition < 0)
            return -1;
        scene->particles.ShareParticleDefinition(sprite->definition);
        VIParticleSystem *system = &scene->particles;
        sprite->emitter.Create(system, system->ParticleDefinition(sprite->definition));
        sprite->bounds = sprite->emitter.StaticBounds();
        sprite->sphere.Init(sprite->bounds);
    } else {
        if (file->ReadBegin(type, version) < 0)
            return -1;
        if (file->ReadEnd() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseSkinSubSpriteObj()
{
    unsigned short type;
    unsigned short version;
    int index;
    int palette;
    VIBBox box;
    unsigned int id;
    unsigned int paletteID;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    file->Read(id);
    file->Read(paletteID);
    file->Read(box.min.x);
    file->Read(box.min.y);
    file->Read(box.min.z);
    file->Read(box.max.x);
    file->Read(box.max.y);
    file->Read(box.max.z);
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_SKIN)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_SKIN, hold);
    if (index < 0)
        return -1;
    VISkinSprite *sprite = (VISkinSprite *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_SKIN, index) < 0)
        return -1;
    sprite->bounds = box;
    sprite->sphere.Init(box);
    if (raster) {
        if (paletteID) {
            if (dictionary->FindTyped(paletteID, VIRESOURCE_PALETTE, palette)) {
                sprite->materialPal = palette;
                if (raster->ShareMaterialPal(sprite->materialPal) < 0)
                    return -1;
            } else {
                return -1;
            }
        }
        sprite->primBuffer = ParseSkinPrimBuffer();
        if (sprite->primBuffer < 0)
            return -1;
        if (raster->SharePrimBuffer(sprite->primBuffer) < 0)
            return -1;
    } else {
        file->ReadBegin(type, version);
        file->ReadEnd();
        sprite->primBuffer = -1;
    }
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseSimpleSubSpriteObj()
{
    unsigned short type;
    unsigned short version;
    int index;
    int palette;
    VIBBox box;
    unsigned int id;
    unsigned int paletteID;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    VIResourceType wanted = VIRESOURCE_SPRITE;
    file->Read(id);
    file->Read(paletteID);
    file->Read(box.min.x);
    file->Read(box.min.y);
    file->Read(box.min.z);
    file->Read(box.max.x);
    file->Read(box.max.y);
    file->Read(box.max.z);
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != wanted)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_SIMPLE, hold);
    if (index < 0)
        return -1;
    VISimpleSprite *sprite = (VISimpleSprite *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_SPRITE, index) < 0)
        return -1;
    sprite->bounds = box;
    sprite->sphere.Init(box);
    if (raster) {
        if (paletteID) {
            if (dictionary->FindTyped(paletteID, VIRESOURCE_PALETTE, palette)) {
                sprite->materialPal = palette;
                if (raster->ShareMaterialPal(sprite->materialPal) < 0)
                    return -1;
            } else {
                return -1;
            }
        }
        sprite->primBuffer = ParsePrimBuffer();
        if (sprite->primBuffer < 0)
            return -1;
        if (raster->SharePrimBuffer(sprite->primBuffer) < 0)
            return -1;
    } else {
        file->ReadBegin(type, version);
        file->ReadEnd();
        sprite->primBuffer = -1;
    }
    if (file->ObjectVersion()) {
        sprite->collBuffer = ParseCollBuffer();
        if (sprite->collBuffer < 0)
            return -1;
        if (collide->ShareCollBuffer(sprite->collBuffer) < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseEffectVolumeSpriteObj()
{
    unsigned short type;
    unsigned short version;
    int index;
    VIBBox box;
    unsigned int id;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    file->Read(id);
    file->Read(box.min.x);
    file->Read(box.min.y);
    file->Read(box.min.z);
    file->Read(box.max.x);
    file->Read(box.max.y);
    file->Read(box.max.z);
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_EFFECTVOLUME)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_EFFECT_VOLUME, hold);
    if (index < 0)
        return -1;
    VIEffectVolumeSprite *sprite = (VIEffectVolumeSprite *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_EFFECTVOLUME, index) < 0)
        return -1;
    sprite->Init(box);
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type == 0xC320) {
        if (raster) {
            int count = file->NumSubObjects();
            for (int i = 0; i < count; i++) {
                if (ParseObject() < 0)
                    return -1;
            }
        }
        if (file->ReadEnd() < 0)
            return -1;
        if (file->ReadBegin(type, version) < 0)
            return -1;
    }
    if (type == 0xC330) {
        int kind;
        unsigned int surfaceID[2];
        float a, b, c, d, density;
        unsigned int flags;
        flags = 0;
        file->Read(kind);
        file->Read(a);
        file->Read(b);
        file->Read(c);
        file->Read(d);
        file->Read(density);
        file->Read(*(int *)&surfaceID[0]);
        file->Read(*(int *)&surfaceID[1]);
        if (version >= 2)
            file->Read(flags);
        if (raster) {
            int surfaces[2] = { -1, -1 };
            for (int i = 0; i < 2; i++) {
                if (dictionary->Find(surfaceID[i], resource, surfaces[i]) && resource != VIRESOURCE_SURFACE)
                    return -1;
            }
            VIEffectVolume &volume = sprite->volume;
            volume.SetType((VIEffectVolumeType)kind, density);
            volume.f28 = d;
            volume.from = a;
            volume.until = b;
            volume.range = c;
            volume.AttachSurface(0, surfaces[0]);
            volume.AttachSurface(1, surfaces[1]);
            volume.SetFlags(flags);
        }
    }
    if (file->ReadEnd() < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}

// `plane` is not used: retail only sets it to zero (0x01175624 the address, 0x01175670 to 0x0117567C the stores).
int VIESFParse::ParseZoneRoom(VIZoneRoom &room)
{
    unsigned short type;
    unsigned short version;
    unsigned int first;
    unsigned int second;
    VIBBox box;
    int kind;
    int doors;
    int vertices;
    int to;
    int flags;
    VIPlane plane;
    VIVect3 at;
    if (progress)
        progress(progressData);
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x3240)
        return -1;
    file->Read(first);
    file->Read(second);
    file->Read(room.flags);
    if (version >= 2) {
        file->Read(box.min.x);
        file->Read(box.min.y);
        file->Read(box.min.z);
        file->Read(box.max.x);
        file->Read(box.max.y);
        file->Read(box.max.z);
    }
    file->Read(doors);
    file->Read(kind);
    if (room.Init(doors, kind, first, second, box) < 0)
        return -1;
    for (int i = 0; i < doors; i++) {
        file->Read(vertices);
        file->Read(to);
        if (version < 2)
            file->Read(flags);
        room.DestRoom(to);
        room.Begin();
        for (int j = 0; j < vertices; j++) {
            file->Read(at.x);
            file->Read(at.y);
            file->Read(at.z);
            room.Vertex(at);
        }
        room.End();
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseWorldZones(VIWorld &world)
{
    unsigned short type;
    unsigned short version;
    VIArray<VIZone> &zones = world.zones;
    for (int i = 0; i < zones.size; i++) {
        zone = &zones[i];
        if (ParseZoneBase(zone->resourceID) < 0)
            return -1;
        if (file->ReadBegin(zone->id, type, version) < 0)
            return -1;
        if (type != 0x3000)
            return -1;
        if (ParseZoneResources() < 0)
            return -1;
        if (ParseZoneActors() < 0)
            return -1;
        if (ParseZoneStaticLightings() < 0)
            return -1;
        if (scene->ReplaceProxyRooms(zones[i]) < 0)
            return -1;
        if (scene->ReplaceStaticProxyActors(zones[i]) < 0)
            return -1;
        if (file->ReadEnd() < 0)
            return -1;
        zone = 0;
    }
    return 0;
}
