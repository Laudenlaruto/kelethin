// VIESFParse: the things a scene file holds, each made and entered into the dictionary.
#include "viesfparse.h"

int VIESFParse::ParseSprite()
{
    unsigned short type;
    unsigned short version;
    int sprite;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    switch (type) {
    case 0x2000:
        sprite = ParseSimpleSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0x2200:
        sprite = ParseHSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0x2700:
        sprite = ParseCSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0x2A00:
        sprite = ParseLODSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0x2B00:
        sprite = ParsePointLightObj();
        if (sprite < 0)
            return -1;
        break;
    case 0xB100:
        sprite = ParseSoundSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0xC100:
        sprite = ParseParticleSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0x2C00:
        sprite = ParseGroupSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0x2D00:
        sprite = ParsePointSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0x2E00:
        sprite = ParseStreamAudioSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0x2F00:
        sprite = ParseFloraSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0xC300:
        sprite = ParseEffectVolumeSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    default:
        sprite = -1;
        if (file->ReadEnd() < 0)
            return -1;
        break;
    }
    return sprite;
}

int VIESFParse::ParseColorBuffer()
{
    unsigned short type;
    unsigned short version;
    int count;
    unsigned int id;
    int palette;
    VIColor32 color;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1220)
        return -1;
    file->Read(id);
    file->Read(count);
    if (!dictionary->FindTyped(id, VIRESOURCE_PRIMBUFFER, palette))
        return -1;
    int index = raster->CreateColorBuffer(hold);
    if (index < 0)
        return -1;
    VIColorBuffer *buffer = raster->ColorBuffer(index);
    if (buffer->Init(palette, *raster) < 0)
        return -1;
    if (buffer->Lock(*raster) < 0)
        return -1;
    for (int i = 0; i < count; i++) {
        file->Read(color.r);
        file->Read(color.g);
        file->Read(color.b);
        file->Read(color.a);
        buffer->Color(color);
    }
    if (buffer->Unlock() < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseRefMap()
{
    unsigned short type;
    unsigned short version;
    int index;
    unsigned int id;
    VIResourceType resource;
    int count;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x5000)
        return -1;
    file->Read(id);
    file->Read(count);
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_REFMAP)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateRefMap(hold);
    if (index < 0)
        return -1;
    VIRefMap *refs = scene->RefMap(index);
    if (id && dictionary->Add(*refs, id, VIRESOURCE_REFMAP, index) < 0)
        return -1;
    if (refs->map.Init(count) < 0)
        return -1;
    for (int i = 0; i < count; i++) {
        int from;
        int to;
        file->Read(from);
        file->Read(to);
        if (refs->Add(from, to) < 0)
            return -1;
    }
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}

int VIESFParse::ParseCSpritePartEmitters(VICSprite &sprite)
{
    unsigned short type;
    unsigned short version;
    int value;
    int count;
    int definition;
    unsigned int id;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2960)
        return -1;
    file->Read(count);
    if (sprite.emitters.Init(count) < 0)
        return -1;
    for (int i = 0; i < count; i++) {
        file->Read(id);
        VIParticleSystem *particles = &scene->particles;
        if (particles && raster) {
            if (!dictionary->FindTyped(id, VIRESOURCE_PARTICLE, definition))
                return -1;
            sprite.emitters[i].definition = definition;
        } else {
            sprite.emitters[i].definition = -1;
        }
        file->Read(value);
        sprite.emitters[i].bound = (VICSpritePartEmitter::BIND)value;
        file->Read(value);
        if (value & 1)
            sprite.emitters[i].flags |= 1;
        file->Read(sprite.emitters[i].node);
        file->Read(value);
        sprite.emitters[i].inWorld = (VICSpritePartEmitter::KIND)value;
        file->Read(value);
        sprite.emitters[i].animation = (VICSpriteAnimID)value;
        file->Read(sprite.emitters[i].trigger);
        file->Read(sprite.emitters[i].duration);
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseZoneTree(VIZoneTree &tree)
{
    unsigned short type;
    unsigned short version;
    int numNodes;
    int numLeaves;
    int i;
    if (progress)
        progress(progressData);
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x3220)
        return -1;
    file->Read(numNodes);
    file->Read(numLeaves);
    if (tree.Init(numNodes, numLeaves) < 0)
        return -1;
    for (i = 0; i < numNodes; i++) {
        file->Read(tree.nodes[i].plane.n.x);
        file->Read(tree.nodes[i].plane.n.y);
        file->Read(tree.nodes[i].plane.n.z);
        file->Read(tree.nodes[i].plane.d);
        file->Read(tree.nodes[i].front);
        file->Read(tree.nodes[i].back);
    }
    for (i = 0; i < numLeaves; i++) {
        file->Read(tree.leaves[i].room);
        file->Read(tree.leaves[i].flags);
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseWorldTree(VIWorldTree &tree)
{
    unsigned short type;
    unsigned short version;
    int numNodes;
    int numLeaves;
    int i;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x8230)
        return -1;
    file->Read(numNodes);
    file->Read(numLeaves);
    if (tree.Init(numNodes, numLeaves) < 0)
        return -1;
    for (i = 0; i < numNodes; i++) {
        file->Read(tree.nodes[i].plane.n.x);
        file->Read(tree.nodes[i].plane.n.y);
        file->Read(tree.nodes[i].plane.n.z);
        file->Read(tree.nodes[i].plane.d);
        file->Read(tree.nodes[i].front);
        file->Read(tree.nodes[i].back);
    }
    for (i = 0; i < numLeaves; i++) {
        file->Read(tree.leaves[i].zone);
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

ptrint VIESFParse::ParseZoneActor()
{
    unsigned short type;
    unsigned short version;
    VIVect3 at;
    VIVect3 rotation;
    float scale;
    VIColor32 color;
    unsigned int id;
    if (progress)
        progress(progressData);
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x6000)
        return -1;
    file->Read(id);
    file->Read(at.x);
    file->Read(at.y);
    file->Read(at.z);
    file->Read(rotation.x);
    file->Read(rotation.y);
    file->Read(rotation.z);
    file->Read(scale);
    file->Read(color.r);
    file->Read(color.g);
    file->Read(color.b);
    file->Read(color.a);
    ptrint index = scene->CreateStaticProxyActor(at, rotation, scale, id, color);
    if (index < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

ptrint VIESFParse::ParseActorObj()
{
    int sprite;
    VIVect3 at;
    VIVect3 rotation;
    float scale;
    unsigned int id;
    unsigned int flags;
    VIResourceType resource;
    VIColor32 color;
    file->Read(id);
    if (file->ObjectVersion())
        file->Read(flags);
    else
        flags = 0;
    file->Read(at.x);
    file->Read(at.y);
    file->Read(at.z);
    file->Read(rotation.x);
    file->Read(rotation.y);
    file->Read(rotation.z);
    file->Read(scale);
    if (file->ObjectVersion() >= 2) {
        file->Read(color.r);
        file->Read(color.g);
        file->Read(color.b);
        file->Read(color.a);
    }
    if (!dictionary->Find(id, resource, sprite))
        return -1;
    ptrint index = scene->CreateActor(at, rotation, scale, sprite);
    if (index < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseZoneFloraSets(VIZoneRadialFlora &flora)
{
    unsigned short type;
    unsigned short version;
    unsigned short subType;
    unsigned short subVersion;
    int numDistances;
    int numSets;
    int i;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x32F0)
        return -1;
    if (file->ReadBegin(subType, subVersion) < 0)
        return -1;
    if (subType != 0x32F4)
        return -1;
    file->Read(numDistances);
    if (flora.dists.Init(numDistances) < 0)
        return -1;
    for (i = 0; i < numDistances; i++) {
        file->Read(flora.dists[i].flags);
        file->Read(flora.dists[i].model);
        file->Read(flora.dists[i].f10);
        file->Read(flora.dists[i].size);
        file->Read(flora.dists[i].spread);
    }
    if (file->ReadEnd() < 0)
        return -1;
    if (file->ReadBegin(subType, subVersion) < 0)
        return -1;
    if (subType != 0x32F8)
        return -1;
    file->Read(numSets);
    if (flora.sets.Init(numSets) < 0)
        return -1;
    for (i = 0; i < numSets; i++) {
        file->Read(flora.sets[i].first);
        file->Read(flora.sets[i].count);
    }
    if (file->ReadEnd() < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseWorldBaseHeader(VIWorld &world)
{
    unsigned short type;
    unsigned short version;
    int kind;
    VIBBox box;
    int rows;
    int columns;
    int layers;
    float size;
    VIVect3 origin;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x8220)
        return -1;
    if (version)
        file->Read(kind);
    else
        kind = 1;
    file->Read(box.min.x);
    file->Read(box.min.y);
    file->Read(box.min.z);
    file->Read(box.max.x);
    file->Read(box.max.y);
    file->Read(box.max.z);
    file->Read(rows);
    file->Read(columns);
    if (version)
        file->Read(layers);
    else
        layers = 4;
    file->Read(size);
    file->Read(origin.x);
    file->Read(origin.y);
    file->Read(origin.z);
    if (world.Init(kind, rows, columns, layers, size, origin, box) < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseWorldZoneProxies(VIWorld &world)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x8210)
        return -1;
    int count;
    file->Read(count);
    for (int i = 0; i < count; i++) {
        int named = 1;          // the version with names
        if (world.zones[i].Init() < 0)
            return -1;
        file->Read(world.zones[i].id);
        file->Read(world.zones[i].resourceID);
        file->Read(world.zones[i].size);
        file->Read(world.zones[i].origin.x);
        file->Read(world.zones[i].origin.y);
        file->Read(world.zones[i].origin.z);
        file->Read(world.zones[i].bounds.min.x);
        file->Read(world.zones[i].bounds.min.y);
        file->Read(world.zones[i].bounds.min.z);
        file->Read(world.zones[i].bounds.max.x);
        file->Read(world.zones[i].bounds.max.y);
        file->Read(world.zones[i].bounds.max.z);
        if (version == named) {
            char name[32];
            file->ReadString(name, 31);
        }
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseSkinLODSpriteObj()
{
    unsigned short type;
    unsigned short version;
    int index;
    VIBBox box;
    unsigned int id;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2A50)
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
    if (ParseSkinLODSpriteSpriteArray() < 0)
        return -1;
    if (ParseSkinLODSpriteLevels(*sprite) < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseGroupSpriteObj()
{
    unsigned short type;
    unsigned short version;
    int index;
    VIBBox box;
    unsigned int id;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2C10)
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
        if (resource != VIRESOURCE_GROUPSPRITE)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_GROUP, hold);
    if (index < 0)
        return -1;
    VIGroupSprite *sprite = (VIGroupSprite *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_GROUPSPRITE, index) < 0)
        return -1;
    sprite->bounds = box;
    sprite->sphere.Init(box);
    if (ParseGroupSpriteSpriteArray() < 0)
        return -1;
    if (ParseGroupSpriteMembers(*sprite) < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParsePointLightObj()
{
    int index;
    float radius;
    VIColor32F color;
    unsigned int id;
    VIResourceType resource;
    file->Read(id);
    file->Read(radius);
    file->Read(color.r);
    file->Read(color.g);
    file->Read(color.b);
    file->Read(color.a);
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_POINTLIGHT)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_POINT_LIGHT, hold);
    if (index < 0)
        return -1;
    VIPointLight *sprite = (VIPointLight *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_POINTLIGHT, index) < 0)
        return -1;
    sprite->SetRadius(radius);
    sprite->color = color;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseStreamAudioSpriteObj()
{
    int value;
    int index;
    unsigned int id;
    VIResourceType resource;
    VIBBox box;
    file->Read(id);
    file->Read(box.min.x);
    file->Read(box.min.y);
    file->Read(box.min.z);
    file->Read(box.max.x);
    file->Read(box.max.y);
    file->Read(box.max.z);
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_STREAMAUDIO)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_STREAM_AUDIO, hold);
    if (index < 0)
        return -1;
    VIStreamAudioSprite *sprite = (VIStreamAudioSprite *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_STREAMAUDIO, index) < 0)
        return -1;
    sprite->Init(box);
    file->ReadString(sprite->name, 127);
    file->Read(sprite->looping);
    file->Read(value);
    sprite->priority = (VIStreamAudioSprite::PRIORITY)value;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseParticleDefinitionObj()
{
    VIParticleSystem *particles = &scene->particles;
    if (!particles)
        return -1;
    if (!scene->raster)
        return file->ReadEnd() < 0 ? -1 : 0;
    unsigned short type;
    unsigned short version;
    int id;
    int index;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    file->Read(id);
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_PARTICLE)
            return -1;
        file->ReadEnd();
        return index;
    }
    int made = scene->particles.CreateParticleDefinition(hold);
    if (made < 0)
        return -1;
    VIParticleDefinition *definition = scene->particles.ParticleDefinition(made);
    if (id && dictionary->Add(*(VIResource *)definition, id, VIRESOURCE_PARTICLE, made) < 0)
        return -1;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type == 0x1000) {
        if (raster) {
            index = ParseSurfaceObj();
            if (index < 0)
                return -1;
        } else {
            file->ReadBegin(type, version);
            file->ReadEnd();
            index = -1;
        }
        if (file->ReadBegin(type, version) < 0)
            return -1;
    }
    if (ParseParticleDefinition(*file, *definition) < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : made;
}

int VIESFParse::ParseStaticLightingObj(VIArray<ptrint> &actors)
{
    unsigned short type;
    unsigned short version;
    int count;
    int actor;
    if (progress)
        progress(progressData);
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x6020)
        return -1;
    file->Read(actor);
    file->Read(count);
    if (file->ReadEnd() < 0)
        return -1;
    int index = scene->CreateStaticLighting(hold);
    if (index < 0)
        return -1;
    VIStaticLighting *lighting = scene->StaticLighting(index);
    if (raster && lighting->Init(count) < 0)
        return -1;
    for (int i = 0; i < count; i++) {
        if (raster) {
            int buffer = ParseColorBuffer();
            lighting->buffers[i] = buffer;
            if (buffer < 0)
                return -1;
        } else {
            file->ReadBegin(type, version);
            file->ReadEnd();
        }
    }
    if (lighting->ShareResources(*raster) < 0)
        return -1;
    if (scene->SetActorLighting(actors[actor], index) < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseAdpcmObj()
{
    unsigned short type;
    unsigned short version;
    int index;
    unsigned int id;
    VIResourceType resource;
    VIAdpcmInfo info;
    if (progress)
        progress(progressData);
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0xB010) {
        file->ReadEnd();
        return -1;
    }
    file->Read(id);
    file->Read(info.channels);
    file->Read(info.blocks);
    file->Read(info.rate);
    file->Read(info.volume);
    file->Read(info.pitch);
    file->Read(info.loop);
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_SOUND)
            return -1;
        file->ReadEnd();
        return index;
    }
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0xB020) {
        file->ReadEnd();
        return -1;
    }
    int size = info.blocks * info.channels * 16;
    unsigned char *data = new unsigned char[size];
    file->Read(data, size);
    delete[] data;
    if (file->ReadEnd() < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseXmObj()
{
    unsigned int id;
    VIResourceType resource;
    int index;
    unsigned short type;
    unsigned short version;
    float volume = 1.0f;
    float pitch = 0.0f;
    if (progress)
        progress(progressData);
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0xB040) {
        file->ReadEnd();
        return -1;
    }
    file->Read(id);
    if (version) {
        file->Read(volume);
        file->Read(pitch);
    }
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_SOUND)
            return -1;
        file->ReadEnd();
        file->ReadEnd();
        return index;
    }
    int size = file->ObjectSize() - 12;
    unsigned char *header = new unsigned char[size];
    file->Read(header, size);
    if (file->ReadEnd() < 0)
        return -1;
    if (*(int *)header != 0) {
        delete[] header;
        return -1;
    }
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0xB060)
        return -1;
    size = file->ObjectSize();
    unsigned char *body = new unsigned char[size];
    file->Read(body, size);
    if (file->ReadEnd() < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}
