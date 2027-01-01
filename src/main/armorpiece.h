// How the models of what a player wears are asked for from his armour cache (playerarmor.cpp, playerdraw.cpp).
#ifndef ARMORPIECE_H
#define ARMORPIECE_H

extern int gamePlayersPresent;
extern "C" __SIZE_TYPE__ strlen(const char *s);

// Asks for the piece `d` of the armour in `cache` (its picture name, without the extension, names it).
inline void cachePiece(ArmorCache *cache, int race, item::description *d, _modelHeader **model, _texture **tex)
{
    if (gamePlayersPresent && d->entry->texture) {
        char name[0x80];
        item::getPicName(name, race, d);
        name[strlen(name) - 4] = 0;
        cacheEquipment(name, cache, model, tex);
    }
}

// The same for what is held in the hand: a thing without a picture of its own shows its model on the ground.
inline void cacheHandPiece(ArmorCache *cache, int race, item::description *d, _modelHeader **model, _texture **tex)
{
    if (!gamePlayersPresent) {
        *tex = 0;
        *model = 0;
    } else if (d->entry->texture) {
        char name[0x80];
        item::getPicName(name, race, d);
        name[strlen(name) - 4] = 0;
        cacheEquipment(name, cache, model, tex);
    } else {
        *model = (_modelHeader *)item::globalItem[d->entry->proxyMeshId].resource0;
        *tex = (_texture *)item::globalItem[d->entry->proxyMeshId].resource1;
    }
}

#endif
