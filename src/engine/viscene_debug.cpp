// VIScene::DebugResources: how much there is of everything.
#define VIARRAY_SIZE
#include "vihsprite.h"
#include "viscene.h"

extern "C" int printf(const char *format, ...);

int VIScene::DebugResources()
{
    int counts[15];
    int i, j;
    int number, size, total;

    for (i = 0; i < 15; i++)
        counts[i] = 0;
    for (i = sprites.Begin(); i != sprites.End(); i = sprites.Next(i))
        counts[sprites[i]->type]++;
    printf("Sprites: %d\n", sprites.Size());
    printf(" Simple: %d\n", counts[1]);
    printf(" Skin: %d\n", counts[3]);
    printf(" HSprite: %d\n", counts[4]);
    printf(" CSprite: %d\n", counts[5]);
    printf(" Name: %d\n", counts[6]);
    printf(" LOD: %d\n", counts[7]);
    printf(" PLight: %d\n", counts[8]);
    printf(" SndSprite: %d\n", counts[9]);
    printf(" Group: %d\n", counts[11]);
    printf(" StreamAudio: %d\n", counts[12]);
    printf(" Flora: %d\n", counts[13]);
    printf(" EffectVolume: %d\n", counts[14]);
    printf("Actors: %d\n", actors.Size());
    printf("Actors Size: %d\n", actors.Size() * sizeof(VIActor));
    printf("Actor Occups: %d\n", occups.Size());
    printf("Actor Occups Size: %d\n", occups.Size() * sizeof(VISceneOccup));

    size = 0;
    for (i = animations.Begin(); i != animations.End(); i = animations.Next(i))
        size += animations[i]->Size();
    total = size;
    printf("Animations: %d\n", animations.Size());
    printf("Animations Size: %d\n", total);

    size = 0;
    number = 0;
    for (i = 0; i < world.zones.Size(); i++) {
        number += world.zones[i].rooms.Size();
        for (j = 0; j < world.zones[i].rooms.Size(); j++)
            size += world.zones[i].rooms[j].dataSize + sizeof(VIZoneRoom);
    }
    total += size;
    printf("Rooms: %d\n", number);
    printf("Rooms Size: %d\n", size);

    number = world.tree.nodes.Size();
    size = world.tree.nodes.Size() * sizeof(VIWorldNode);
    number += world.tree.leaves.Size();
    size += world.tree.leaves.Size() * sizeof(VIWorldLeaf);
    for (i = 0; i < world.zones.Size(); i++) {
        number += world.zones[i].tree.nodes.Size();
        size += world.zones[i].tree.nodes.Size() * sizeof(VIZoneNode);
        number += world.zones[i].tree.leaves.Size();
        size += world.zones[i].tree.leaves.Size() * sizeof(VIZoneLeaf);
    }
    printf("Scene Tree Nodes: %d\n", number);
    printf("Scene Tree Nodes Size: %d\n", size);
    total += size;

    number = staticLightings.Size();
    size = 0;
    for (i = staticLightings.Begin(); i != staticLightings.End(); i = staticLightings.Next(i)) {
        size += sizeof(VIStaticLighting);
        size += staticLightings[i]->buffers.Size() * sizeof(int);
    }
    total += size;
    printf("Static Lighting Objects: %d\n", number);
    printf("Static Lighting Objects Size: %d\n", size);
    printf("Total Scene Allocations: %d\n", total);
    return total;
}
