// VIESFParse: reading a whole scene file.
#include "viesfparse.h"

int VIESFParse::Parse(const char *name, VIScene &scene)
{
    VIObjFile input;
    this->scene = &scene;
    dictionary = scene.dictionary;
    raster = scene.raster;
    collide = scene.collide;
    sound = scene.sound;
    zone = 0;
    file = &input;
    if (input.Open(name, VIObjFile::READ) < 0)
        return -1;
    if (input.FileType() != 0xAB4F)
        return -1;
    int i;
    int count = input.NumObjects();
    for (i = 0; i < count; i++) {
        if (ParseObject() < 0)
            return -1;
    }
    if (input.Close() < 0)
        return -1;
    this->scene = 0;
    dictionary = 0;
    raster = 0;
    sound = 0;
    collide = 0;
    zone = 0;
    file = 0;
    return 0;
}

int VIESFParse::Parse(VIObjFile &input, VIScene &scene)
{
    this->scene = &scene;
    dictionary = scene.dictionary;
    raster = scene.raster;
    collide = scene.collide;
    sound = scene.sound;
    zone = 0;
    file = &input;
    if (input.FileType() != 0xAB4F)
        return -1;
    int count = input.NumObjects();
    for (int i = 0; i < count; i++) {
        if (ParseObject() < 0)
            return -1;
    }
    this->scene = 0;
    dictionary = 0;
    raster = 0;
    sound = 0;
    collide = 0;
    zone = 0;
    file = 0;
    return 0;
}

int VIESFParse::ParseZoneResource(VIObjFile &input, int index, VIScene &scene)
{
    this->scene = &scene;
    dictionary = scene.dictionary;
    raster = scene.raster;
    collide = scene.collide;
    sound = scene.sound;
    zone = &scene.world.zones[index];
    file = &input;
    if (input.FileType() != 0xAB4F)
        return -1;
    int count = input.NumObjects();
    for (int i = 0; i < count; i++) {
        if (ParseZoneResource() < 0)
            return -1;
    }
    this->scene = 0;
    dictionary = 0;
    raster = 0;
    sound = 0;
    collide = 0;
    zone = 0;
    file = 0;
    return 0;
}

int VIESFParse::ParseSprite(const char *name, VIScene &scene)
{
    VIObjFile input;
    this->scene = &scene;
    dictionary = scene.dictionary;
    raster = scene.raster;
    collide = scene.collide;
    sound = scene.sound;
    zone = 0;
    file = &input;
    if (input.Open(name, VIObjFile::READ) < 0)
        return -1;
    if (input.FileType() != 0xAB4F)
        return -1;
    if (input.NumObjects() != 1)
        return -1;
    int index = ParseSprite();
    if (index < 0)
        return -1;
    if (input.Close() < 0)
        return -1;
    this->scene = 0;
    dictionary = 0;
    raster = 0;
    sound = 0;
    collide = 0;
    zone = 0;
    file = 0;
    return index;
}

int VIESFParse::ParseSound(const char *name, VIScene &scene)
{
    VIObjFile input;
    this->scene = &scene;
    dictionary = scene.dictionary;
    raster = scene.raster;
    collide = scene.collide;
    sound = scene.sound;
    zone = 0;
    file = &input;
    if (input.Open(name, VIObjFile::READ) < 0)
        return -1;
    if (input.FileType() != 0xAB4F)
        return -1;
    if (input.NumObjects() != 1)
        return -1;
    int index = ParseSound();
    if (index < 0)
        return -1;
    if (input.Close() < 0)
        return -1;
    this->scene = 0;
    dictionary = 0;
    raster = 0;
    sound = 0;
    collide = 0;
    zone = 0;
    file = 0;
    return index;
}

int VIESFParse::ParseResourceFile(const char *name, int skip, VIScene &scene, VIResourceDir &directory)
{
    VIObjFile input;
    this->scene = &scene;
    dictionary = scene.dictionary;
    raster = scene.raster;
    collide = scene.collide;
    sound = scene.sound;
    zone = 0;
    file = &input;
    if (input.Open(name, VIObjFile::READ) < 0)
        return -1;
    if (input.FileType() != 0xAB4F)
        return -1;
    if (ParseResourceDir(skip, directory) < 0)
        return -1;
    if (input.Close() < 0)
        return -1;
    this->scene = 0;
    dictionary = 0;
    raster = 0;
    sound = 0;
    collide = 0;
    zone = 0;
    file = 0;
    return 0;
}

int VIESFParse::ParseWorld(const char *name, int justBase, VIScene &scene)
{
    VIObjFile input;
    this->scene = &scene;
    dictionary = scene.dictionary;
    raster = scene.raster;
    collide = scene.collide;
    sound = scene.sound;
    zone = 0;
    file = &input;
    if (input.Open(name, VIObjFile::READ) < 0)
        return -1;
    if (input.FileType() != 0xAB4F)
        return -1;
    if (input.NumObjects() != 1)
        return -1;
    if (ParseWorld(justBase) < 0)
        return -1;
    if (input.Close() < 0)
        return -1;
    this->scene = 0;
    dictionary = 0;
    raster = 0;
    sound = 0;
    collide = 0;
    zone = 0;
    file = 0;
    return 0;
}
