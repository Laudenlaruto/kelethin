// main/Player's drawing: the character (msg_draw) and what it wears (drawAttachments).
extern int gamePlayersPresent;          // here, before net.h: the address of cache_007CB770 in drawAttachments depends on it
#include "net.h"
#include "item.h"
#include "player.h"
#include "pad.h"
#include "gameobject.h"
#include "armorpiece.h"

extern int levelFlags;
extern char interfaceOn;
extern int charAnimTest;                // frames since the idle test animation of the screen began (0 = not running)
extern "C" char *strstr(const char *s, const char *sub);
long long modelGetActiveChunks(_modelHeader *m, int set);
void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b, int lod);
void modelResetOptionalParams();
void modelSetAttachmentFlip();
void modelSetHalo(HaloDef *h, int n);

// Draws every piece the player wears or holds onto the character, then the hair and the beard as far as the headgear leaves them free.
// Each piece takes the parts of the body it hides out of activeChunks.
void Player::drawAttachments(_drawRecord *rec, float halo)
{
    _modelHeader *model = 0;
    _texture *tex = 0;
    activeChunks = -1;
    PlayerGold *g = &player[slot];
    if (charAnimTest >= 273)
        activeChunks = modelGetActiveChunks(modelHeader, 1);
    int covered = 0;
    for (int i = 0; i < 16; i++) {
        if (!g->equipped[i])
            continue;
        item::description *weapon = g->weaponSets[g->weaponSet];
        if (weapon && i == 3 && weapon->entry->weaponKind == 4)
            continue;
        item::description *d = g->equipped[i];
        item::itemTableEntry *e = d->entry;
        int kind = e->armorKind;
        if (kind == 8 || kind == 5 || kind == 6 || kind == 7 || kind == 14)
            continue;
        if (!interfaceOn && (levelFlags & 0x10000000)) {
            if (kind == 2 || kind == 0 || kind == 3)
                continue;
        }
        switch (i) {
        case 4:
            cachePiece(&cache_007CB770[0][slot], g->texIndex, d, &model, &tex);
            break;
        case 10:
            cachePiece(&cache_007CB770[1][slot], g->texIndex, d, &model, &tex);
            break;
        case 9:
            cachePiece(&cache_007CB770[2][slot], g->texIndex, d, &model, &tex);
            break;
        case 11:
            cachePiece(&cache_007CB770[3][slot], g->texIndex, d, &model, &tex);
            break;
        case 12:
            cachePiece(&cache_007CB770[4][slot], g->texIndex, d, &model, &tex);
            break;
        case 13:
            cachePiece(&cache_007CB770[5][slot], g->texIndex, d, &model, &tex);
            break;
        case 2:
            if (!released && !vehicle)
                cacheHandPiece(&cache_007CB770[6][slot], g->texIndex, d, &model, &tex);
            break;
        case 0:
            if (!released && !vehicle)
                cacheHandPiece(&cache_007CB770[7][slot], g->texIndex, d, &model, &tex);
            break;
        case 1:
            if (!released && !vehicle)
                cacheHandPiece(&cache_007CB770[8][slot], g->texIndex, d, &model, &tex);
            break;
        case 3:
            cacheHandPiece(&cache_007CB770[9][slot], g->texIndex, d, &model, &tex);
            break;
        default:
            if ((!released && !vehicle) || interfaceOn) {
                model = (_modelHeader *)item::globalItem[item::getProxyMeshId(d)].resource0;
                tex = (_texture *)item::globalItem[item::getProxyMeshId(d)].resource1;
            }
            break;
        }
        if (!model || !tex)
            continue;
        if (g->texIndex != 7) {
            if (d->entry->armorKind == 11 && !strstr(d->entry->name, "circlet"))
                covered = 1;
        }
        if (g->texIndex == 7) {
            if (d->entry->armorKind == 11 && !strstr(d->entry->texture, "cloth1") && !strstr(d->entry->name, "circlet"))
                covered = 1;
            if (d->entry->armorKind == 4 && strstr(d->entry->texture, "cloth3body"))
                covered = 1;
        }
        if (g->texIndex == 9) {
            if (strstr(d->entry->name, "chain") && d->entry->armorKind == 4)
                covered = 1;
        }
        item::setupHalo(d, halo);
        int hand = -1;
        if (i == 1)
            hand = 1;
        unsigned long hide = -1;
        if (d->entry->armorKind == 3) {
            int set = 0;
            switch (g->texIndex) {
            case 0:
                set = 1;
                break;
            case 9:
                set = 2;
                break;
            case 8:
                set = 3;
                break;
            case 7:
                set = 4;
                break;
            case 6:
                set = 5;
                break;
            case 5:
                set = 6;
                break;
            case 4:
                set = 7;
                break;
            case 3:
                set = 8;
                break;
            case 2:
                set = 9;
                break;
            case 1:
                break;
            }
            hide = modelGetActiveChunks(model, 1L << set);
        }
        if (hand != -1 && g->texIndex == 2)
            modelSetAttachmentFlip();
        modelDrawAttachment(model, tex, 1, modelHeader, rec, hide, hand, 0);
        if (hand != -1)
            modelResetOptionalParams();
        activeChunks &= ~*(long long *)model;
    }
    if (!covered) {
        modelSetHalo(0, 0);
        if (hair && hairTexture) {
            modelDrawAttachment(hair, hairTexture, 1, modelHeader, rec, -1, -1, 0);
            activeChunks &= ~*(long long *)hair;
        }
    }
    int open = 0;
    if (g->equipped[11] && (strstr(g->equipped[11]->entry->name, "leatherhelmet") || g->texIndex == 6))
        open = 1;
    if (!covered || open) {
        if (beard && beardTexture) {
            modelDrawAttachment(beard, beardTexture, 1, modelHeader, rec, -1, -1, 0);
            activeChunks &= ~*(long long *)beard;
        }
    }
    modelResetOptionalParams();
}

#include "vec.h"
#include "math3d.h"
extern Point3 worldCameraPos;
extern char cutMode;
extern char thereIsACutPlayer;
extern char engineCurrentLevelName[];
extern int gamePause, gameControlPaused;
extern char hudNetWaiting;
extern char gameHidePlayers;
extern int shopActiveFrame;
extern int shipOn;
extern int frameNm;
extern char netNetworkMode;
extern Matrix44 worldViewMatrix;
extern short healColor[4];              // the green a drinking player glows with, and the phase of its pulse
extern short healPulse[4];
extern int spellAlpha[];
extern int haloColor[4][4];
extern _texture *haloTexture1;
extern "C" int strcmp(const char *a, const char *b);
extern "C" void *memset(void *p, int c, __SIZE_TYPE__ n);
int DLG_Active();
int netGetCameraCustomControl(int p);
int netPlayerIsLocal(int p);
void lightSetAmbientOffset(short *offset);
void lightResetOptionalParams();
void *lumpFindResource(char *lump, char *name);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void matRot(Matrix34 *m, int axis, short angle);
float matTransform(Point3 *out, Matrix44 *m, Point3 *in);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir, float scale);
void P_FaceSprite(Point3 at, float size, float spin, int r, int g, int b, int a, _texture *tex, short blend, int layer);
void textureDrawColor(_texture *tex, int x, int y, int z, unsigned int color);

// What is added to the ambient light while the player is drawn.
struct AmbientOffset {
    short c[4];
    AmbientOffset() { memset(this, 0, sizeof(*this)); }
};

// How far in front of the camera a point lies.
inline float viewDepth(const Point3 &p)
{
    Point3 d(p.x - worldCameraPos.x, p.y - worldCameraPos.y, p.z - worldCameraPos.z);
    Point3 ahead(worldCameraMatrix.m[2], worldCameraMatrix.m[5], worldCameraMatrix.m[8]);
    return dot(d, ahead);
}

// Draws the player: not in a cut scene that has a player of its own, nor when the camera stands in him. The light on him pulses while he
// heals and takes the colour of what holds him; on a ship the ship is drawn instead. Then what he wears, the glow of a spell in
// both hands, and the sign over a player of the net game who is busy.
void Player::msg_draw()
{
    if (cutMode && !cutPlayer && thereIsACutPlayer && strcmp(engineCurrentLevelName, "bronzeht") && strcmp(engineCurrentLevelName, "gnomehub")
        && strcmp(engineCurrentLevelName, "nas")) {
        hidden = 1;
        return;
    }
    if (!gamePause && !gameControlPaused && !DLG_Active() && !netGetCameraCustomControl(slot) && !hudNetWaiting && netPlayerIsLocal(slot))
        playerItemScan(0, 1);
    if (netGetCameraCustomControl(slot)) {
        int inside = viewDepth(pos) < 84.0f;
        if (inside) {
            hidden = 1;
            return;
        }
    }
    hidden = 0;
    if (frameNm - 4 < shopActiveFrame && frameNm + 4 >= shopActiveFrame)
        return;
    if (gameHidePlayers)
        return;
    if (!gamePlayersPresent)
        return;
    maybeDrawMultiPlayerMarkers();
    PlayerGold *g = &player[slot];
    AmbientOffset glow;
    if (flags & 8) {
        glow.c[0] = 0;
        lightSetAmbientOffset(glow.c);
    } else if (g->hpv.healthPool > 0.1f) {
        if (fabsf(g->hpv.healthPool) < 0.8f) {
            healColor[slot] -= 3;
            if (healColor[slot] < 0) {
                healColor[slot] = 0;
                healPulse[slot] = 0;
            }
        } else if (healColor[slot] < 60) {
            healColor[slot] += 3;
        }
        healPulse[slot] += 960;
        short *color = &healColor[slot];
        glow.c[0] = *color + (int)(isin(healPulse[slot]) * 24.0f);
        if (glow.c[0] < 0)
            glow.c[0] = 0;
        lightSetAmbientOffset(glow.c);
    }
    for (int i = 0; i < 16; i++) {
        if (timers[i]) {
            short color[4];
            for (int k = 0; k < 4; k++)
                color[k] = (int)ambientOffset[k];
            lightSetAmbientOffset(color);
            break;
        }
    }
    if (riseTime) {
        glow.c[2] = glow.c[3] = riseTime * 15;
        glow.c[1] = glow.c[0] = glow.c[3] >> 1;
        lightSetAmbientOffset(glow.c);
    }
    if (shipOn) {
        Matrix34 m;
        matMakeTransYaw(&m, pos + Point3(0.0f, 0.0f, 5.8f), heading);
        matRot(&m, 0, 0);
        _modelHeader *ship = (_modelHeader *)lumpFindResource("ship.lmp", "ship.vif");
        _texture *skin = (_texture *)lumpFindResource("ship.lmp", "ship.tex");
        modelDraw(ship, skin, 1, pos, &m, 0, -1, 0, 0);
        modelResetOptionalParams();
    } else {
        _drawRecord *rec = draw(modelHeader, bodyTexture, 0);
        float depth = fabsf(viewDepth(pos));
        float halo = 5.0f;
        if (depth < 360.0f) {
            halo -= (360.0f - depth) * (6.5f / 360.0f);
            if (halo < 1.0f)
                halo = 1.0f;
        }
        drawAttachments(rec, halo);
    }
    lightResetOptionalParams();
    if (spellAlpha[slot] > 0) {
        Point3 a;
        Point3 b;
        modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 0, &a, 0, 1.0f);
        modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 1, &b, 0, 1.0f);
        P_FaceSprite(a, 5.0f, isin(frameNm << 10) * 250.0f + 8000.0f, haloColor[slot][0], haloColor[slot][1], haloColor[slot][2], spellAlpha[slot], haloTexture1, 0, 2);
        P_FaceSprite(b, 5.0f, isin(frameNm << 10) * 250.0f + 8000.0f, haloColor[slot][0], haloColor[slot][1], haloColor[slot][2], spellAlpha[slot], haloTexture1, 0, 2);
    }
    if (netNetworkMode && (flags & 0x400000) && !netPlayerIsLocal(slot) && !DLG_Active()) {
        Point3 at(pos.x, pos.y, pos.z + 84.0f);
        Point3 screen;
        float w = 1.0f / matTransform(&screen, &worldViewMatrix, &at);
        screen *= w;
        _texture *busy = (_texture *)lumpFindResource("icons.lmp", "busy.tex");
        int x = (int)(screen.x * 0.5f) + 293;
        int y = (int)screen.y + 166;
        textureDrawColor(busy, x, y, 5, ((int)(isin(frameNm << 10) * 16.0f + 112.0f) << 24) | 0x808080);
    }
}
