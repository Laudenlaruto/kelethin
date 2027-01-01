// VIESFParse: lists of a scene file, each read into its place.
#include "viesfparse.h"

// One object of a list, or -1.
inline int VIESFParse::ParseHSpriteAnim()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2600)
        return -1;
    int index = ParseHSpriteAnimObj();
    if (index >= 0)
        return index;
    return -1;
}

inline int VIESFParse::ParseParticleDefinition()
{
    unsigned short type;
    unsigned short version;
    int definition;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0xC000) {
        definition = -1;
        if (file->ReadEnd() < 0)
            return -1;
    } else {
        definition = ParseParticleDefinitionObj();
        if (definition < 0)
            return -1;
    }
    return definition;
}

int VIESFParse::ParseSurfaces(VIArray<int> &surfaces)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1001)
        return -1;
    int i = 0;
    if (surfaces.Init(file->NumSubObjects()) < 0)
        return -1;
    for (; i < file->NumSubObjects(); i++) {
        int surface = ParseSurface();
        if (surface < 0)
            return -1;
        surfaces[i] = surface;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

ptrint VIESFParse::ParseMaterial()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1100)
        return -1;
    ptrint index = raster->CreateMaterial(hold);
    if (index < 0)
        return -1;
    if (ParseMaterial(raster->Material(index)) < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseHSpriteTriggers(VIHSprite &sprite)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2450)
        return -1;
    int count;
    file->Read(count);
    if (sprite.triggers.Init(count) < 0)
        return -1;
    for (int i = 0; i < count; i++)
        file->Read(sprite.triggers[i].id);
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseHSpriteAnimArray()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2610)
        return -1;
    int count = file->NumSubObjects();
    for (int i = 0; i < count; i++) {
        if (ParseHSpriteAnim() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseHSpriteAttachments(VIHSprite &sprite)
{
    int count;
    unsigned short type;
    unsigned short version;
    int index;
    unsigned int id;
    int kind;
    int node;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2500)
        return -1;
    file->Read(count);
    for (int i = 0; i < count; i++) {
        VIResourceType resource;
        file->Read(kind);
        file->Read(id);
        file->Read(node);
        switch (kind) {
        case 0:
            resource = VIRESOURCE_SPRITE;
            break;
        case 1:
            resource = VIRESOURCE_SKIN;
            break;
        default:
            return -1;
        }
        if (id) {
            if (!dictionary->FindTyped(id, resource, index) || (node == -1 ? sprite.AttachSkin(index, *scene) : sprite.Attach(index, node, *scene)) < 0)
                return -1;
        }
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseHSpriteSpriteArray()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2220)
        return -1;
    int count = file->NumSubObjects();
    for (int i = 0; i < count; i++) {
        if (ParseSubSprite() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseCSpriteSkinList(VICSprite &sprite)
{
    unsigned short type;
    unsigned short version;
    int slot;
    int count;
    int index;
    unsigned int id;
    VIResourceType resource;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2900)
        return -1;
    file->Read(count);
    for (int i = 0; i < count; i++) {
        file->Read(id);
        file->Read(slot);
        int skin = slot;
        index = -1;
        if (id && !dictionary->Find(id, resource, index))
            return -1;
        sprite.skins[skin] = index;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseCSpriteNodeIDList(VICSprite &sprite)
{
    unsigned short type;
    unsigned short version;
    int id;
    int count;
    int node;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2915)
        return -1;
    file->Read(count);
    for (int i = 0; i < count; i++) {
        file->Read(id);
        int which = id;
        if (!version)
            which = 3;
        file->Read(node);
        sprite.nodeIDs[which] = node;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseCSpriteASlotList(VICSprite &sprite)
{
    unsigned short type;
    unsigned short version;
    int id;
    int count;
    int node;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2920)
        return -1;
    file->Read(count);
    for (int i = 0; i < count; i++) {
        file->Read(id);
        int which = id;
        file->Read(node);
        sprite.items[which].node = node;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseCSpriteTSlotList(VICSprite &sprite)
{
    unsigned short type;
    unsigned short version;
    int id;
    int count;
    int material;
    int layer;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2930)
        return -1;
    file->Read(count);
    for (int i = 0; i < count; i++) {
        file->Read(id);
        int which = id;
        file->Read(material);
        file->Read(layer);
        sprite.textSlots[which].material = material;
        sprite.textSlots[which].layer = layer;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseCSpriteContSound(VICSprite &sprite)
{
    unsigned short type;
    unsigned short version;
    int index;
    unsigned int id;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2940)
        return -1;
    file->Read(id);
    if (sound && id) {
        if (!dictionary->FindTyped(id, VIRESOURCE_SOUND, index))
            return -1;
        sprite.sound.sound = index;
    } else {
        sprite.sound.sound = -1;
    }
    file->Read(sprite.sound.volume);
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseCSpritePartDefinitions()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2950)
        return -1;
    for (int i = 0; i < file->NumSubObjects(); i++) {
        if (ParseParticleDefinition() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseCSpriteSpriteArray()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2800)
        return -1;
    int count = file->NumSubObjects();
    for (int i = 0; i < count; i++) {
        if (ParseSubSprite() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseZoneBaseObj()
{
    VIArray<ptrint> actors;
    if (scene->RemoveActorsFromZone(*zone, actors) < 0)
        return -1;
    if (ParseZoneTree(zone->tree) < 0)
        return -1;
    if (ParseZonePreTranslations(*zone) < 0)
        return -1;
    if (ParseZoneRooms(*zone) < 0)
        return -1;
    if (ParseResourceTable(zone->resources) < 0)
        return -1;
    if (ParseZoneStaticTable(zone->statics) < 0)
        return -1;
    if (file->ObjectVersion()) {
        if (ParseZoneFlora() < 0)
            return -1;
        zone->flora.Precalc(*scene);
    }
    if (scene->UpdateActors(actors) < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    return 0;
}

int VIESFParse::ParseZonePreTranslations(VIZone &zone)
{
    unsigned short type;
    unsigned short version;
    int count;
    VIVect3 at;
    if (progress)
        progress(progressData);
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x3250)
        return -1;
    file->Read(count);
    if (zone.preTranslations.Init(count) < 0)
        return -1;
    for (int i = 0; i < count; i++) {
        file->Read(at.x);
        file->Read(at.y);
        file->Read(at.z);
        zone.preTranslations[i] = at;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseZoneRooms(VIZone &zone)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x3230)
        return -1;
    if (zone.rooms.Init(file->NumSubObjects()) < 0)
        return -1;
    for (int i = 0; i < file->NumSubObjects(); i++) {
        if (ParseZoneRoom(zone.rooms[i]) < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseZoneStaticTable(VIArray<VIZoneStaticTableElem> &table)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x32C0)
        return -1;
    int count;
    file->Read(count);
    if (table.Init(count) < 0)
        return -1;
    for (int i = 0; i < count; i++) {
        file->Read(table[i].table);
        file->Read(table[i].tableSize);
        file->Read(table[i].second);
        file->Read(table[i].secondSize);
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseZoneFloraSpriteArray(VIZoneRadialFlora &flora)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x32E0)
        return -1;
    if (flora.models.Init(file->NumSubObjects()) < 0)
        return -1;
    for (int i = 0; i < file->NumSubObjects(); i++) {
        int sprite = ParseSprite();
        if (sprite < 0)
            return -1;
        flora.models[i].sprite = sprite;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseZoneRoomActorsObj()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x3280)
        return -1;
    int index;
    file->Read(index);
    if (file->ReadEnd() < 0)
        return -1;
    VIZoneRoom &room = zone->rooms[index];
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x6040)
        return -1;
    if (room.actors.Init(file->NumSubObjects()) < 0)
        return -1;
    for (int i = 0; i < file->NumSubObjects(); i++) {
        room.actors[i] = ParseZoneActor();
        if (room.actors[i] < 0)
            return -1;
    }
    if (file->ReadEnd() < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseZoneRoomStaticLightingsObj()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x32A0)
        return -1;
    int index;
    file->Read(index);
    if (file->ReadEnd() < 0)
        return -1;
    VIZoneRoom &room = zone->rooms[index];
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x6030)
        return -1;
    if (room.statics.Init(file->NumSubObjects()) < 0)
        return -1;
    for (int i = 0; i < file->NumSubObjects(); i++) {
        room.statics[i] = ParseStaticLighting(room.actors);
        if (room.statics[i] < 0)
            return -1;
    }
    if (file->ReadEnd() < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseWorldObj(int justBase)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x8100)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    if (ParseWorldBase(scene->world) < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    if (!justBase && ParseWorldZones(scene->world) < 0)
        return -1;
    return 0;
}

int VIESFParse::ParseWorldBase(VIWorld &world)
{
    if (scene->RemoveAllActors() < 0)
        return -1;
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x8200)
        return -1;
    if (version && ParseWorldBaseHeader(scene->world) < 0)
        return -1;
    if (ParseWorldZoneProxies(scene->world) < 0)
        return -1;
    if (ParseWorldTree(scene->world.tree) < 0)
        return -1;
    if (version >= 2 && ParseWorldRegions(scene->world) < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    return scene->UpdateAllActors() < 0 ? -1 : 0;
}

int VIESFParse::ParseWorldRegions(VIWorld &world)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x8240)
        return -1;
    for (int i = 0; i < world.Regions().size; i++)
        file->Read(world.Regions()[i].kind);
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseResourceDirObj(int skip, VIResourceDir &directory)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0xA010)
        return -1;
    if (!skip) {
        int count = file->NumSubObjects();
        for (int i = 0; i < count; i++) {
            if (ParseObject() < 0)
                return -1;
        }
    }
    if (file->ReadEnd() < 0)
        return -1;
    if (ParseResourceTable(directory.elements) < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseResourceTable(VIArray<VIResourceElem> &table)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x9000)
        return -1;
    int count;
    file->Read(count);
    if (table.Init(count) < 0)
        return -1;
    for (int i = 0; i < count; i++) {
        file->Read(table[i].place);
        file->Read(table[i].size);
        file->Read(table[i].id);
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseLODSpriteSpriteArray()
{
    unsigned short type;
    unsigned short version;
    int i;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2A20)
        return -1;
    if (version == 0) {
        int count = file->NumSubObjects();
        for (i = 0; i < count; i++) {
            if (ParseSubSprite() < 0)
                return -1;
        }
    } else {
        int count = file->NumSubObjects();
        for (i = 0; i < count; i++) {
            if (ParseSprite() < 0)
                return -1;
        }
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseLODSpriteLevels(VILODSprite &sprite)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2A30)
        return -1;
    file->Read(sprite.count);
    for (int i = 0; i < sprite.count; i++) {
        unsigned int id;
        VIResourceType resource;
        file->Read(id);
        if (!dictionary->Find(id, resource, sprite.levels[i].sprite) || scene->ShareSprite(sprite.levels[i].sprite) < 0)
            return -1;
        file->Read(sprite.levels[i].distance);
    }
    if (sprite.count)
        sprite.lodOffDistance = sprite.levels[sprite.count - 1].distance;
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseSkinLODSpriteLevels(VILODSprite &sprite)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2A70)
        return -1;
    file->Read(sprite.count);
    for (int i = 0; i < sprite.count; i++) {
        unsigned int id;
        VIResourceType resource;
        file->Read(id);
        if (!dictionary->Find(id, resource, sprite.levels[i].sprite) || scene->ShareSprite(sprite.levels[i].sprite) < 0)
            return -1;
        file->Read(sprite.levels[i].distance);
    }
    if (sprite.count)
        sprite.lodOffDistance = sprite.levels[sprite.count - 1].distance;
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseSkinLODSpriteSpriteArray()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2A60)
        return -1;
    int count = file->NumSubObjects();
    for (int i = 0; i < count; i++) {
        if (ParseSubSprite() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseGroupSpriteSpriteArray()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2C20)
        return -1;
    int count = file->NumSubObjects();
    for (int i = 0; i < count; i++) {
        if (ParseSprite() < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseGroupSpriteMembers(VIGroupSprite &sprite)
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2C30)
        return -1;
    file->Read(sprite.count);
    for (int i = 0; i < sprite.count; i++) {
        unsigned int id;
        VIResourceType resource;
        file->Read(id);
        if (!dictionary->Find(id, resource, sprite.members[i].sprite) || scene->ShareSprite(sprite.members[i].sprite) < 0)
            return -1;
        file->Read(sprite.members[i].position.x);
        file->Read(sprite.members[i].position.y);
        file->Read(sprite.members[i].position.z);
        file->Read(sprite.members[i].scale);
        file->Read(sprite.members[i].hpr.x);
        file->Read(sprite.members[i].hpr.y);
        file->Read(sprite.members[i].hpr.z);
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParsePointSpriteObj()
{
    int index;
    int kind;
    unsigned int id;
    VIResourceType resource;
    file->Read(id);
    file->Read(kind);
    VIPointType point = (VIPointType)kind;
    if (id && dictionary->Find(id, resource, index)) {
        if (resource != VIRESOURCE_POINTSPRITE)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateSprite(VISPRITE_POINT, hold);
    if (index < 0)
        return -1;
    VIPointSprite *sprite = (VIPointSprite *)scene->Sprite(index);
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_POINTSPRITE, index) < 0)
        return -1;
    sprite->Init(point);
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseSoundArray()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0xB070)
        return -1;
    if (sound) {
        for (int i = 0; i < file->NumSubObjects(); i++) {
            if (ParseSound() < 0)
                return -1;
        }
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseSound()
{
    unsigned short type;
    unsigned short version;
    int index;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    switch (type) {
    case 0xB000:
        index = ParseAdpcmObj();
        if (index < 0)
            return -1;
        break;
    case 0xB030:
        index = ParseXmObj();
        if (index < 0)
            return -1;
        break;
    default:
        index = -1;
        if (file->ReadEnd() < 0)
            return -1;
        break;
    }
    return index;
}

int VIESFParse::ParseSubSprite()
{
    unsigned short type;
    unsigned short version;
    int sprite;
    if (progress)
        progress(progressData);
    if (file->ReadBegin(type, version) < 0)
        return -1;
    switch (type) {
    case 0x2310:
        sprite = ParseSimpleSubSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0x2320:
        sprite = ParseSkinSubSpriteObj();
        if (sprite < 0)
            return -1;
        break;
    case 0x2A40:
        sprite = ParseSkinLODSpriteObj();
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
