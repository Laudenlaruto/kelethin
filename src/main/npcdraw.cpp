// NPC::msg_draw (main/NPC), on its own.
#include "../ptrint.h"
#include "gameobject.h"
#include "creature.h"
#include "math3d.h"
#include "net.h"
#include "monsters.h"
#include "vec.h"

void modelGetCharAttachmentPos(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Point3 *at, Point3 *dir, float speed);
extern "C" int sprintf(char *dst, const char *fmt, ...);
extern "C" int strcmp(const char *a, const char *b);
extern "C" int strcasecmp(const char *a, const char *b);
extern "C" char *strstr(const char *a, const char *b);
int playerSelectionRunning();
int playerSelectionNPCVisible(NPC *n);
long long playerSelectionGetNPCActiveChunks(NPC *n);
void playerSelectionNPCDraw(NPC *n, _modelHeader *m, _drawRecord *record);
int scriptStart(char *name);
void _textureDrawColor(_texture *t, int x, int y, int layer, unsigned int color);
void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b, int lod);
float ef1Noise(int seed);
extern Point3 worldCameraPos;
extern Matrix44 worldViewMatrix;
extern Camera *gameCam;
extern char cutMode;
extern _texture *haloTexture2;

static inline bool cameraFollows() { return gameCam->mode == 1; }

inline float distance(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

// Someone to talk to: from far with the simple model, with an exclamation mark over him while he has something to say; the king's eye glows, and two of
// them hold something.
void NPC::msg_draw()
{
    Point3 way = pos - worldCameraPos;
    Point3 front(worldViewMatrix.m[2], worldViewMatrix.m[6], worldViewMatrix.m[10]);
    _modelHeader *body = model;
    _texture *skin = texture;
    if (dot(way, front) > 0.0f)
        return;
    if (playerSelectionRunning() && !playerSelectionNPCVisible(this))
        return;
    float range = 240.0f;
    if (cutMode)
        range = 300.0f;
    if (distance(pos, worldCameraPos) > range) {
        if (f42A < 0) {
            char name[80];
            sprintf(name, "low%s", modelName);
            body = (_modelHeader *)lumpFindResource(lumpName, name);
            sprintf(name, "low%s", textureName);
            skin = (_texture *)lumpFindResource(lumpName, name);
#ifdef FAYDARK_PC
            if (!body)          // some have no model for the distance; the PS2 reads zeros at address 0 then, and draws nothing
                return;
#endif
            activeChunks = modelGetActiveChunks(body, chunkSet);
        }
        if (gameCam && cameraFollows() && findTagString("exclamation", 0) && scriptStart(findTagString("exclamation", 0)) == 1) {
            Point3 over(pos.x, pos.y, pos.z + 72.0f);
            if (findTagString("exclamationShort", 0))
                over.z = pos.z + 48.0f;
            Point3 screen;
            float w = matTransform(&screen, &worldViewMatrix, &over);
            screen *= 1.0f / w;
            _texture *mark = (_texture *)lumpFindResource("icons.lmp", "exclaim.tex");
            int y = (int)screen.y + 166;
            int x = (int)(screen.x * 0.5f) + 293;
            _textureDrawColor(mark, x, y, 5, ((int)(isin(frameNm << 10) * 16.0f + 112.0f) << 24) | 0x808080);
        }
    } else {
        activeChunks = modelGetActiveChunks(model, chunkSet);
    }
    if (!cutMode && !strcasecmp(f42C, "firlow")) {
        char name[80];
        sprintf(name, "low%s", modelName);
        body = (_modelHeader *)lumpFindResource(lumpName, name);
        sprintf(name, "low%s", textureName);
        skin = (_texture *)lumpFindResource(lumpName, name);
        activeChunks = modelGetActiveChunks(body, chunkSet);
    }
    if (strstr(lumpName, "select"))
        activeChunks = playerSelectionGetNPCActiveChunks(this);
    _drawRecord *record = draw(body, skin, 0);
    if (!strcmp(lumpName, "we_king.lmp")) {
        int size = (int)(ef1Noise((int)(ADDRESS_SEED(this) * 0x19660D + frameNm * 16 + 0x7EFE41)) * 500.0f);
        Point3 at, dir;
        modelGetCharAttachmentPos(body, pos, heading, &animation, 0, &at, &dir, speedScale);
        P_FaceSprite(at, 5.0f, size + 4000, 84, 101, 46, 94, haloTexture2, 0, 2);
    }
    if (strstr(lumpName, "select"))
        playerSelectionNPCDraw(this, body, record);
    if (!strcmp(lumpName, "superorc.lmp")) {
        char name[80];
        sprintf(name, "cleever.vif");
        _modelHeader *thing = (_modelHeader *)lumpFindResource(lumpName, name);
        sprintf(name, "cleever.tex");
        _texture *look = (_texture *)lumpFindResource(lumpName, name);
        modelDrawAttachment(thing, look, 0, body, record, -1, -1, 0);
    }
    if (!strcmp(lumpName, "pelyshor.lmp")) {
        char name[80];
        sprintf(name, "thehorn.vif");
        _modelHeader *thing = (_modelHeader *)lumpFindResource(lumpName, name);
        sprintf(name, "thehorn.tex");
        _texture *look = (_texture *)lumpFindResource(lumpName, name);
        modelDrawAttachment(thing, look, 0, body, record, -1, -1, 0);
    }
}
