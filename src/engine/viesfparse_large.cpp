// VIESFParse: animations, creatures, fonts, particles and spell effects. The classes are partial.
#include "vispelleffect.h"
#include "viesfparse.h"
#include "vispelleffectsystem.h"
#include "esfparse.h"
#include "virfont.h"

struct VIPackQuat {
    VIPackQuat() { x = 0; y = 0; z = 0; w = 0; }

    short x, y, z, w;
};

// Small functions of the unit that retail expands here (listed from the files they stand in).
inline int VIESFParse::ParseSurface()
{
    unsigned short type, version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1000)
        return -1;
    int result = ParseSurfaceObj();
    if (result < 0)
        return -1;
    return result;
}

inline int VIESFParse::ParseSurfaceArray()
{
    unsigned short type;
    unsigned short version;
    int i;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1001)
        return -1;
    for (i = 0; i < file->NumSubObjects(); i++) {
        if (ParseSurface() < 0) {
            return -1;
        }
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

inline int VIESFParse::ParseMaterialPal()
{
    unsigned short type;
    unsigned short version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x1110)
        return -1;
    return ParseMaterialPalObj();
}

inline int VIESFParse::ParseHSpriteAnim()
{
    unsigned short type, version;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2600)
        return -1;
    int result = ParseHSpriteAnimObj();
    if (result < 0)
        return -1;
    return result;
}

int VIESFParse::ParseHSpriteHierarchy(VIHSprite &sprite)
{
    unsigned short type, version;
    int numNodes;
    int parent;
    VIQuat rotation;
    float scale;
    VIVect3 position;
    VIVect3 fixScale;
    int i;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x2400)
        return -1;
    if (version) {
        file->Read(sprite.lod.count);
        for (i = 0; i < sprite.lod.count; i++)
            file->Read(sprite.lod.distances[i]);
    }
    file->Read(numNodes);
    if (sprite.nodes.Init(numNodes) < 0)
        return -1;
    if (sprite.matrices.Init(numNodes) < 0)
        return -1;
    for (i = 0; i < numNodes; i++) {
        int node;
        file->Read(parent);
        if (parent != -1) {
            node = sprite.Add(parent);
            if (node < 0)
                return -1;
        } else {
            node = sprite.AddRoot();
            if (node < 0)
                return -1;
        }
        file->Read(rotation.x);
        file->Read(rotation.y);
        file->Read(rotation.z);
        file->Read(rotation.w);
        file->Read(scale);
        file->Read(position.x);
        file->Read(position.y);
        file->Read(position.z);
        if (sprite.SetNodeBindPose(node, rotation, scale, position) < 0)
            return -1;
        if (version)
            file->Read(sprite.nodes[node].level);
        if (version > 1) {
            file->Read(fixScale.x);
            file->Read(fixScale.y);
            file->Read(fixScale.z);
        } else {
            fixScale[0] = fixScale[1] = fixScale[2] = 1.0f;
        }
        if (sprite.SetNodeFixScale(node, fixScale) < 0)
            return -1;
    }
    return file->ReadEnd() < 0 ? -1 : 0;
}

int VIESFParse::ParseHSpriteAnimArray()
{
    unsigned short type, version;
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

int VIESFParse::ParseHSpriteAnimObj()
{
    int value, numNodes, numFrames, numKeys;
    float rate, speed;
    int id;
    int key;
    float time;
    int index;
    unsigned int resource;
    VIResourceType found;
    int playback;
    VIHSpriteAnimFormat format;
    int i, j;

    if (progress)
        progress(progressData);
    file->Read(resource);
    if (file->ObjectVersion() > 1) {
        file->Read(value);
        format = (VIHSpriteAnimFormat)value;
    } else {
        format = VIHSPRITEANIM_FRAMES;
    }
    file->Read(numNodes);
    file->Read(numFrames);
    if (file->ObjectVersion() > 2)
        file->Read(numKeys);
    else
        numKeys = 0;
    file->Read(rate);
    if (file->ObjectVersion() > 0) {
        file->Read(speed);
        file->Read(playback);
    } else {
        speed = 1.0f;
        playback = 0;
    }
    if (resource && dictionary->Find(resource, found, index)) {
        if (found != VIRESOURCE_ANIMATION)
            return -1;
        file->ReadEnd();
        return index;
    }

    index = scene->CreateAnimation(hold);
    if (index < 0)
        return -1;
    VIHSpriteAnim *animation = scene->Animation(index);
    if (resource && dictionary->Add(*(VIResource *)animation, resource, VIRESOURCE_ANIMATION, index) < 0)
        return -1;
    if (animation->Init(format, numNodes, numFrames, numKeys, rate, speed, (VIPlaybackType)playback) < 0)
        return -1;

    switch (format) {
    case VIHSPRITEANIM_FRAMES: {
        if (animation->format != VIHSPRITEANIM_FRAMES)
            return -1;
        VIHSpriteFrame frame;
        for (i = 0; i < numNodes; i++) {
            file->Read(id);
            if (animation->SetNodeRefID(i, id) < 0)
                return -1;
            for (j = 0; j < numFrames; j++) {
                file->Read(frame.rotation.x);
                file->Read(frame.rotation.y);
                file->Read(frame.rotation.z);
                file->Read(frame.rotation.w);
                file->Read(frame.scale);
                file->Read(frame.position.x);
                file->Read(frame.position.y);
                file->Read(frame.position.z);
                if (animation->SetNodeFrame(i, j, frame) < 0)
                    return -1;
            }
        }
        break;
    }
    case VIHSPRITEANIM_PACKED:
        switch (animation->format) {
        case VIHSPRITEANIM_PACKED: {
            VIHSpritePackFrame frame;
            for (i = 0; i < numNodes; i++) {
                file->Read(id);
                if (animation->SetNodeRefID(i, id) < 0)
                    return -1;
                for (j = 0; j < numFrames; j++) {
                    file->Read(frame.rotation.x);
                    file->Read(frame.rotation.y);
                    file->Read(frame.rotation.z);
                    file->Read(frame.rotation.w);
                    file->Read(frame.location.x);
                    file->Read(frame.location.y);
                    file->Read(frame.location.z);
                    file->Read(frame.location.w);
                    if (animation->SetNodeFrame(i, j, frame) < 0)
                        return -1;
                }
            }
            break;
        }
        case VIHSPRITEANIM_FRAMES: {
            VIHSpritePackFrame packed;
            VIHSpriteFrame frame;
            for (i = 0; i < numNodes; i++) {
                file->Read(id);
                if (animation->SetNodeRefID(i, id) < 0)
                    return -1;
                for (j = 0; j < numFrames; j++) {
                    file->Read(packed.rotation.x);
                    file->Read(packed.rotation.y);
                    file->Read(packed.rotation.z);
                    file->Read(packed.rotation.w);
                    file->Read(packed.location.x);
                    file->Read(packed.location.y);
                    file->Read(packed.location.z);
                    file->Read(packed.location.w);
                    frame.Unpack(packed);
                    if (animation->SetNodeFrame(i, j, frame) < 0)
                        return -1;
                }
            }
            break;
        }
        default:
            return -1;
        }
        break;
    default:
        return -1;
    }

    for (i = 0; i < numKeys; i++) {
        file->Read(key);
        file->Read(time);
        animation->SetKeyframe(i, key, time);
    }
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}

// Does not match yet (retail works out the address of Insert's second argument anew in every round), but it has to stand here: the
// delay slots of ParseCSpriteObj depend on what is defined above it.
int VIESFParse::ParseRefMap()
{
    unsigned short type, version;
    int index;
    unsigned int id;
    VIResourceType found;
    int count;
    int from, to;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (type != 0x5000)
        return -1;
    file->Read(id);
    file->Read(count);
    if (id && dictionary->Find(id, found, index)) {
        if (found != VIRESOURCE_REFMAP)
            return -1;
        file->ReadEnd();
        return index;
    }
    index = scene->CreateRefMap(hold);
    if (index < 0)
        return -1;
    VIRefMap *references = scene->RefMap(index);
    if (id && dictionary->Add(*(VIResource *)references, id, VIRESOURCE_REFMAP, index) < 0)
        return -1;
    if (references->map.Init(count) < 0)
        return -1;
    for (int i = 0; i < count; i++) {
        file->Read(from);
        file->Read(to);
        if (references->Add(from, to) < 0)
            return -1;
    }
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}

int VIESFParse::ParseCSpriteObj()
{
    unsigned short type, version;
    int index;
    int value;
    unsigned int id;
    VIResourceType found;
    VIBBox box;
    float scale;
    int f44;
    VICSpriteSkelType skeleton;
    VICSpriteRace race;
    VICSpriteSex sex;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    file->Read(id);
    file->Read(box.min.x);
    file->Read(box.min.y);
    file->Read(box.min.z);
    file->Read(box.max.x);
    file->Read(box.max.y);
    file->Read(box.max.z);
    if (version > 0) {
        file->Read(value);
        skeleton = (VICSpriteSkelType)value;
    } else {
        skeleton = (VICSpriteSkelType)0;
    }
    if (version > 1)
        file->Read(scale);
    else
        scale = 1.0f;
    if (version > 2) {
        file->Read(value);
        race = (VICSpriteRace)value;
        file->Read(value);
        sex = (VICSpriteSex)value;
    } else {
        race = VICSPRITE_RACE_NONE;
        sex = (VICSpriteSex)0;
    }
    if (version > 3)
        file->Read(f44);
    else
        f44 = 1;
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, found, index)) {
        if (found != VIRESOURCE_CSPRITE)
            return -1;
        file->ReadEnd();
        return index;
    }

    index = scene->CreateSprite(VISPRITE_CSPRITE, hold);
    if (index < 0)
        return -1;
    VICSprite *sprite = (VICSprite *)scene->Sprite(index);
    if (sprite->Init(skeleton, race, sex, scale, f44) < 0)
        return -1;
    if (id && dictionary->Add(*(VIResource *)sprite, id, VIRESOURCE_CSPRITE, index) < 0)
        return -1;
    sprite->bounds = box;
    sprite->sphere.Init(box);

    if (raster) {
        if (file->ObjectVersion() < 3) {
            if (ParseSurfaceArray() < 0)
                return -1;
        }
        sprite->palette = ParseMaterialPal();
        if (sprite->palette < 0)
            return -1;
        sprite->bonds = ParseRefMap();
        if (sprite->bonds < 0)
            return -1;
    } else {
        if (file->ObjectVersion() < 3) {
            file->ReadBegin(type, version);
            file->ReadEnd();
        }
        file->ReadBegin(type, version);
        file->ReadEnd();
        file->ReadBegin(type, version);
        file->ReadEnd();
    }
    if (file->ObjectVersion() > 3) {
        if (ParseSoundArray() < 0)
            return -1;
    }
    if (ParseCSpriteSpriteArray() < 0)
        return -1;
    if (ParseHSpriteAnimArray() < 0)
        return -1;
    if (ParseHSpriteHierarchy(*sprite) < 0)
        return -1;
    sprite->refMap = ParseRefMap();
    if (sprite->refMap < 0)
        return -1;
    if (file->ObjectVersion() > 3) {
        if (ParseHSpriteTriggers(*sprite) < 0)
            return -1;
    }
    if (ParseCSpriteSkinList(*sprite) < 0)
        return -1;
    if (ParseCSpritePlayList(*sprite) < 0)
        return -1;
    if (file->ObjectVersion() > 1) {
        if (ParseCSpriteNodeIDList(*sprite) < 0)
            return -1;
    }
    if (file->ObjectVersion() > 0) {
        if (ParseCSpriteASlotList(*sprite) < 0)
            return -1;
    }
    if (file->ObjectVersion() > 4) {
        if (ParseCSpriteTSlotList(*sprite) < 0)
            return -1;
    }
    if (file->ObjectVersion() > 5) {
        if (ParseCSpriteContSound(*sprite) < 0)
            return -1;
    }
    if (file->ObjectVersion() > 6) {
        if (ParseCSpritePartDefinitions() < 0)
            return -1;
    }
    if (file->ObjectVersion() > 6) {
        if (ParseCSpritePartEmitters(*sprite) < 0)
            return -1;
    }
    if (sprite->SetDefaultEntries() < 0)
        return -1;
    if (raster)
        sprite->InitTextSlots(*raster);
    if (sprite->SetAnimPriorities() < 0)
        return -1;
    if (sprite->SetAnimSoundChannels() < 0)
        return -1;
    if (sprite->Share(*scene, raster) < 0)
        return -1;
    if (sprite->SetDefaults(*scene) < 0)
        return -1;
    if (sprite->CalcLODOffDist(*scene) < 0)
        return -1;
    if (sprite->CreateParticleEmitters(*scene) < 0)
        return -1;
    return file->ReadEnd() < 0 ? -1 : index;
}

int VIESFParse::ParseCSpriteSpriteArray()
{
    unsigned short type, version;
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

int VIESFParse::ParseFontObj()
{
    unsigned short type, version;
    unsigned int id;
    VIResourceType found;
    int numChars, height;
    int f14 = 1;
    VIPixelStore store;
    int numColors, paletteSize;
    int size, pitch;
    unsigned char *to = 0;
    int index;
    int value;
    int i, j;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    file->Read(id);
    file->Read(numChars);
    file->Read(height);
    file->Read(value);
    VIBitDepth depth = (VIBitDepth)value;
    if (version)
        file->Read(f14);
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, found, index)) {
        if (found != VIRESOURCE_FONT)
            return -1;
        file->ReadEnd();
        return index;
    }

    index = raster->CreateFont(hold);
    if (index < 0)
        return -1;
    VIRFont *font = raster->Font(index);
    unsigned char *widths = new unsigned char[numChars];
    if (!widths)
        return -1;
    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (file->Read(widths, numChars) < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    if (font->Init(*raster, *dictionary, numChars, widths, height, depth, f14) < 0)
        return -1;
    if (id && dictionary->Add(*(VIResource *)font, id, VIRESOURCE_FONT, index) < 0)
        return -1;
    if (font->Lock(*raster) < 0)
        return -1;

    if (file->ReadBegin(type, version) < 0)
        return -1;
    if (depth == (VIBitDepth)0 || depth == (VIBitDepth)1) {
        file->Read(numColors);
        if (file->Read((unsigned char *)palette, numColors * 4) < 0)
            return -1;
        if (font->IsPalettized()) {
            if (font->Palette(paletteSize, store, &to) < 0)
                return -1;
            if (Convert32(store, (unsigned char *)palette, to, numColors < paletteSize ? numColors : paletteSize) < 0)
                return -1;
        }
    }
    store = font->PixelStore();
    for (i = 0; i < numChars; i++) {
        unsigned short c;
        if (progress)
            progress(progressData);
        file->Read(c);
        file->Read(size);
        if (font->BeginChar(c, pitch, &to) < 0)
            return -1;
        for (j = 0; j < height; j++) {
            unsigned char line[256];
            if (file->Read(line, size) < 0)
                return -1;
            switch (depth) {
            case (VIBitDepth)0:
                if (Convert4(store, line, to, widths[i]) < 0)
                    return -1;
                break;
            case (VIBitDepth)1:
                if (Convert8(store, line, to, widths[i]) < 0)
                    return -1;
                break;
            case (VIBitDepth)2:
                if (Convert16(store, line, to, widths[i]) < 0)
                    return -1;
                break;
            case (VIBitDepth)3:
                if (Convert24(store, line, to, widths[i]) < 0)
                    return -1;
                break;
            case (VIBitDepth)4:
                if (Convert32(store, line, to, widths[i]) < 0)
                    return -1;
                break;
            default:
                return -1;
            }
            to += pitch;
        }
        if (font->EndChar() < 0)
            return -1;
    }
    if (file->ReadEnd() < 0)
        return -1;
    if (font->Unlock(*raster) < 0)
        return -1;
    delete[] widths;
    return 0;
}

int VIESFParse::ParseParticleDefinition(VIObjFile &from, VIParticleDefinition &definition)
{
    float value;
    int number;
    int numMotifs;
    unsigned int texture;
    VIColor32F color;
    VIVect3 vect;
    char name[32];
    VIResourceType found;
    int index;
    int version = from.ObjectVersion();

    from.Read(texture);
    from.Read(number);
    definition.SetBlendMode((VIParticleDefinitionEx::BLENDMODE)number);
    from.Read(number);
    definition.SetZWrite(number != 0);
    from.Read(number);
    definition.SetZTest(number != 0);
    from.Read(number);
    definition.SetTextureConfiguration(number);
    from.Read(numMotifs);
    if (texture && dictionary && dictionary->Find(texture, found, index)) {
        if (found != VIRESOURCE_SURFACE)
            return -1;
        definition.SetTexture(index, *raster, *dictionary);
    }

    for (int i = 0; i < numMotifs + 1; i++) {
        VIParticleAttributes *attributes;
        if (i == 0) {
            attributes = &definition;
        } else {
            VIParticleMotif *motif = definition.CreateMotif();
            from.Read((unsigned char *)name, sizeof(name));
            motif->SetName(name);
            attributes = motif;
        }
        from.Read(value);
        attributes->SetFriction(value);
        from.Read(value);
        attributes->SetBirthrate(value);
        from.Read(value);
        attributes->SetBirthrateVar(value);
        from.Read(value);
        attributes->SetLifespan(value);
        from.Read(value);
        attributes->SetLifespanVar(value);
        from.Read(value);
        attributes->SetVelocity(value);
        from.Read(value);
        attributes->SetVelocityVar(value);
        from.Read(value);
        attributes->SetStartSize(value);
        from.Read(value);
        attributes->SetStartSizeVar(value);
        from.Read(value);
        attributes->SetEndSize(value);
        from.Read(value);
        attributes->SetEndSizeVar(value);
        from.Read(value);
        attributes->SetInheritVelocity(value);
        from.Read(value);
        attributes->SetDeltaSpawn(value);
        from.Read((unsigned char *)&color, sizeof(color));
        attributes->SetStartColorVar(color);
        from.Read((unsigned char *)&color, sizeof(color));
        attributes->SetEndColorVar(color);
        for (int j = 0; j < 32; j++) {
            from.Read((unsigned char *)&color, sizeof(color));
            attributes->SetGradientColor(j, color);
        }
        from.Read(value);
        attributes->SetGradientRepeat(value);
        from.Read((unsigned char *)&vect, sizeof(vect));
        attributes->SetInnerOffset(vect);
        from.Read((unsigned char *)&vect, sizeof(vect));
        attributes->SetInnerHprVar(vect);
        from.Read((unsigned char *)&vect, sizeof(vect));
        attributes->SetOuterOffset(vect);
        from.Read((unsigned char *)&vect, sizeof(vect));
        attributes->SetOuterHprVar(vect);
        from.Read((unsigned char *)&vect, sizeof(vect));
        attributes->SetNozzleAxis(vect);
        from.Read((unsigned char *)&vect, sizeof(vect));
        attributes->SetNozzleHprVar(vect);
        if (version > 0) {
            from.Read(number);
            attributes->SetGravityOn(number);
        } else {
            attributes->SetGravityOn(0);
        }
    }
    from.ReadEnd();
    return 0;
}

int VIESFParse::ParseSpellEffectObj()
{
    unsigned short type, version;
    int id;
    VIResourceType found;
    int index;
    int count;
    int i, j;
    int objectVersion = file->ObjectVersion();

    if (file->ReadBegin(type, version) < 0)
        return -1;
    file->Read(id);
    if (file->ReadEnd() < 0)
        return -1;
    if (id && dictionary->Find(id, found, index)) {
        if (found != VIRESOURCE_SPELLEFFECT)
            return -1;
        file->ReadEnd();
        return index;
    }

    int begun = 0;
    if (objectVersion > 0) {
        if (file->ReadBegin(type, version) < 0)
            return -1;
        if (type == 0xC230) {
            if (scene->raster) {
                int objects = file->NumSubObjects();
                for (i = 0; i < objects; i++) {
                    if (ParseObject() < 0)
                        return -1;
                }
            }
            if (file->ReadEnd() < 0)
                return -1;
        } else {
            begun = 1;
        }
    }
    index = scene->spellEffects.CreateSpellEffect(hold);
    if (index == -1)
        return -1;
    VISpellEffect *effect = scene->spellEffects.SpellEffect(index);
    if (!effect)
        return -1;
    if (effect->Create(scene) < 0)
        return -1;
    if (id && dictionary->Add(*(VIResource *)effect, id, VIRESOURCE_SPELLEFFECT, index) < 0)
        return -1;
    if (!begun) {
        if (file->ReadBegin(type, version) < 0)
            return -1;
    }

    for (i = 0; i < 3; i++) {
        VISpellEventList *list;
        switch (i) {
        case 0:
            list = &effect->casterEvents;
            break;
        case 1:
            list = &effect->targetEvents;
            break;
        case 2:
            list = &effect->otherEvents;
            break;
        }
        file->Read(count);
        list->Create(count, scene);
        for (j = 0; j < count; j++) {
            VISpellEvent &event = list->events[j];
            file->Read((unsigned int &)event.type);
            file->Read(event.id);
            file->Read(event.value);
            file->Read(event.flags);
            file->Read(event.f10);
            file->Read(event.scale);
            file->Read(event.f18);
            file->Read(event.f1C);
            file->Read(event.f20);
            file->Read(event.f24);
            file->Read(event.f28);
            if (objectVersion < 2 && event.type == SPELLEVENT_WAIT)
                event.flags = 5000;
            switch (event.type) {
            case SPELLEVENT_CREATEEMITTER:
            case SPELLEVENT_TARGETPROJECTILE:
                if (scene->raster) {
                    if (event.value != -1 && event.value != 0) {
                        if (dictionary->Find(event.value, found, index)) {
                            event.value = index;
                            scene->particles.ShareParticleDefinition(event.value);
                        } else {
                            return -1;
                        }
                    } else {
                        event.value = -1;
                    }
                } else {
                    event.value = -1;
                }
                break;
            case SPELLEVENT_CREATESPRITE:
            case SPELLEVENT_CREATESOUND:
                if (scene->raster) {
                    if (dictionary->Find(event.value, found, index)) {
                        event.value = index;
                        scene->ShareSprite(event.value);
                    } else {
                        return -1;
                    }
                } else {
                    event.value = -1;
                }
                break;
            }
        }
    }
    if (file->ReadEnd() < 0)
        return -1;
    if (file->ReadEnd() < 0)
        return -1;
    return index;
}
