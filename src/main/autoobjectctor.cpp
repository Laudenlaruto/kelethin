// AutoObject's constructor and AutoObject::msg_draw (main/AutoProp), on their own.
#include "autoprop.h"
#include "objectlists.h"
#include "vec.h"

extern "C" int sprintf(char *, const char *, ...);
void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);
_drawRecord *modelDraw(_modelHeader *m, _texture *t, int a, Point3 at, Matrix34 *mat, AnimationState *st,
                       unsigned long flags, _drawRecord *rec, int b);
void modelResetOptionalParams();
void lightResetOptionalParams();
void lightSetAmbientColor(short *c);
void modelSetShadowScale(float f);
extern char modelClippingOn;
extern const char _ctype_[];
#define isupper(c) ((_ctype_ + 1)[(unsigned)(c)] & 01)

static inline int toLower(int c)
{
    return isupper(c) ? c + 32 : c;
}

static inline int minimum(int a, int b) { return a < b ? a : b; }

// How far apart two places are.
static inline float distance(const Point3 &a, const Point3 &b)
{
    float x = a.x - b.x;
    float y = a.y - b.y;
    float z = a.z - b.z;
    return sqrtf(x * x + y * y + z * z);
}

// How far apart two places are in the plane.
static inline float flatDistance(const Point3 &a, const Point3 &b)
{
    float x = a.x - b.x;
    float y = a.y - b.y;
    return sqrtf(x * x + y * y);
}

// The name is copied lower-cased up to the first '-', ';' or ','; "LumpName" (or that name) + ".lmp" is the lump,
// "<name>.vif" / "<name>.tex" the model and texture in it; radius/radius2/height tags and the model's bounding box give the
// collision (0x1C, 0x20) and draw (0x28, 0x29) extents.
AutoObject::AutoObject(char *name, Point3 pos, short heading, char **res) : GameObject(pos, 0, res)
{
    char *dst = modelName;
    this->heading = heading;
    for (; *name && *name != '-' && *name != ';' && *name != ','; name++, dst++)
        *dst = toLower(*name);
    *dst = 0;
    if (findTagString("LumpName", 0))
        strcpy(lumpName, findTagString("LumpName", 0));
    else
        strcpy(lumpName, modelName);
    strcat(lumpName, ".lmp");
    char file[32];
    strcpy(file, modelName);
    strcat(file, ".vif");
    model = (_modelHeader *)lumpFindResource(lumpName, file);
    strcpy(file, modelName);
    strcat(file, ".tex");
    texture = (_texture *)lumpFindResource(lumpName, file);
    radius = 12.0f;
    height = 60.0f;
    if (findTagString("radius", 0)) {
        radius = (float)findTagInt("radius", 0);
        if (radius == 0.0f)
            flags |= 1;
    }
    if (findTagString("radius2", 0)) {
        radius = (float)findTagInt("radius2", 0);
        if (radius == 0.0f)
            flags |= 1;
    }
    if (findTagInt("height", 0))
        height = (float)findTagInt("height", 0);
    c28 = (unsigned char)radius;
    c29 = (unsigned char)height;
    if (model) {
        int x0, y0, z0, x1, y1, z1;
        modelGetBoundingBox(model, -1, &x0, &y0, &z0, &x1, &y1, &z1);
        Point3 a(x0, y0, z0);
        Point3 b(x1, y1, z1);
        c28 = (unsigned char)(flatDistance(a, b) * 0.5f);
        if ((unsigned char)c28 < radius)
            c28 = (unsigned char)radius;
        a = Point3(x0, y0, z0);
        b = Point3(x0, y0, z1);
        c29 = (unsigned char)(distance(a, b) * 0.5f);
        if ((unsigned char)c29 < radius)
            c29 = (unsigned char)radius;
    }
    if (findTagString("drawradius", 0)) {
        int v = findTagInt("drawradius", 0);
        c28 = minimum(255, v);
    }
    if (findTagString("drawheight", 0)) {
        int v = findTagInt("drawheight", 0);
        c29 = minimum(255, v);
    }
    animInitState(&anim);
    if (!cutMode) {
        char *script = findTagString("initScript", 0);
        if (script)
            scriptStart(script);
    }
    multiwak = findTagString("multiwak", 0) != 0;
    if (findTagInt("fullbright", 0))
        drawFlags |= 2;
}

// Draws the model (and its shadow); a prop with "multiwak" tags also draws each extra model named by the tags.
void AutoObject::msg_draw()
{
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading);
    AnimationState *st = anim.count ? &anim : 0;
    _drawRecord *rec = 0;
    if (flags & 0x100) {
        static short flashColor[4] = {255, 255, 255, 0};      // flashColor.1053
        lightSetAmbientColor(flashColor);
    }
    modelSetShadowScale(2.0f);
    if (!(drawFlags & 1))
        rec = modelDrawShadow(model, 1, &mat, st, 0);
    if ((unsigned char)c29 == 0xFF || (unsigned char)c28 == 0xFF)
        modelClippingOn = 1;
    if (drawFlags & 2) {
        short amb[4] = {128, 128, 128, 0};
        lightSetAmbientColor(amb);
        lightSetAmbientOnly();
    }
    modelDraw(model, texture, 1, pos, &mat, st, chunks, rec, 0);
    if (multiwak) {
        char vif[0x80];
        char tex[0x80];
        int i = 0;
        char *tag;
        while ((tag = findTagString("multiwak", i++)) != 0) {
            sprintf(vif, "%s.vif", tag);
            sprintf(tex, "%s.tex", tag);
            _modelHeader *m = (_modelHeader *)lumpFindResource(lumpName, vif);
            _texture *t = (_texture *)lumpFindResource(lumpName, tex);
            if (!(drawFlags & 1))
                rec = modelDrawShadow(m, 1, &mat, st, 0);
            modelDraw(m, t, 1, pos, &mat, st, -1, rec, 0);
        }
    }
    modelResetOptionalParams();
    if ((flags & 0x100) || (drawFlags & 2)) {
        lightResetOptionalParams();
        flags &= ~0x100;
    }
}
