// Lighting (main/Light).
#include "light.h"
#include "vec.h"

// Transforms the scene's two directional lights into camera space (the second one's direction is flattened by half and
// normalised) and keeps a copy for the characters' light.
void transformSceneLightTask()
{
    matTransform34Vec(&scene.dirA, &worldCameraMatrix, &scene.dir0);
    scene.dirA.z = -scene.dirA.z;
    Point3 v;
    Point3 *pv = &v;
    v.x = -scene.dir0.x;
    v.y = -scene.dir0.y;
    v.z = scene.dir0.z * 0.5f;
    float inv = 1.0f / sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    charDirectDir = scene.dirA;
    v.x = v.x * inv;
    v.y = v.y * inv;
    v.z = v.z * inv;
    matTransform34Vec(&scene.dirB, &worldCameraMatrix, pv);
    scene.dirB.z = -scene.dirB.z;
    charDirectDir2 = scene.dirB;
}

void lightSetSceneLights(Point3 dir, int r, int g, int b, int a, int ar, int ag, int ab, int aa, int level)
{
    float inv = 1.0f / sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    dir.x = dir.x * inv;
    dir.y = dir.y * inv;
    dir.z = dir.z * inv;
    scene.dir0 = dir;
    scene.ambient[3] = aa;
    scene.colC[0] = r;
    scene.colC[1] = g;
    scene.colC[2] = b;
    scene.colC[3] = a;
    scene.ambient[0] = ar;
    scene.ambient[1] = ag;
    scene.ambient[2] = ab;
    scene.colB[3] = aa;
    scene.colA[0] = r;
    scene.colA[1] = g;
    scene.colA[2] = b;
    scene.colA[3] = a;
    scene.colB[0] = ar;
    scene.colB[1] = ag;
    scene.colB[2] = ab;
    scene.pad34 = level;
    transformSceneLightTask();
    lightResetOptionalParams();
}

void lightPushSceneLights(Point3 dir, int r, int g, int b, int a, int ar, int ag, int ab, int aa, int level)
{
    if (interfaceMode <= 0) {
        interfaceMode++;
        Point3 d = dir;
        Point3 *pd = &d;
        savedScene = scene;
        float inv = 1.0f / sqrtf(pd->x * pd->x + d.y * d.y + d.z * d.z);
        pd->x = pd->x * inv;
        d.y = d.y * inv;
        d.z = d.z * inv;
        scene.dir0 = d;
        scene.colC[0] = r;
        scene.colC[1] = g;
        scene.colC[2] = b;
        scene.colC[3] = a;
        scene.ambient[0] = ar;
        scene.ambient[3] = aa;
        scene.colA[0] = r;
        scene.colA[1] = g;
        scene.colA[2] = b;
        scene.colA[3] = a;
        scene.colB[0] = ar;
        scene.ambient[1] = ag;
        scene.ambient[2] = ab;
        scene.colB[1] = ag;
        scene.colB[2] = ab;
        scene.colB[3] = aa;
        scene.pad34 = level;
        transformSceneLightTask();
        lightResetOptionalParams();
    }
}

void lightInit()
{
    Point3 v;
    v.x = -1.0f;
    v.y = -1.0f;
    v.z = 1.0f;
    Point3 d = v;
    Point3 *pd = &d;
    float inv = 1.0f / sqrtf(pd->x * pd->x + d.y * d.y + d.z * d.z);
    pd->x = pd->x * inv;
    d.y = d.y * inv;
    d.z = d.z * inv;
    scene.dir0 = d;
    scene.colC[0] = 0x40;
    scene.colC[1] = 0x46;
    scene.colC[2] = 0x50;
    scene.colA[0] = 0x40;
    scene.colA[1] = 0x46;
    scene.colA[2] = 0x50;
    scene.pad34 = 0x80;
    scene.ambient[0] = 0x20;
    scene.ambient[1] = 0x20;
    scene.ambient[2] = 0x20;
    scene.ambient[3] = 0;
    scene.colA[3] = 0;
    scene.colB[0] = 0x20;
    scene.colB[1] = 0x20;
    scene.colB[3] = 0;
    scene.colB[2] = 0x20;
    scene.colC[3] = 0;
    transformSceneLightTask();
    lightResetOptionalParams();
    engineAddTask(transformSceneLightTask, 12, (char *)D_00461DD0, 0);
}

void lightSetColorScale(float r, float g, float b)
{
    charScaleR = r;
    charScaleG = g;
    charScaleB = b;
    charAmbient[0] = (int)(charAmbient[0] * r);
    charAmbient[1] = (int)(charAmbient[1] * g);
    charAmbient[2] = (int)(charAmbient[2] * b);
    charDirect[0] = (int)(charDirect[0] * r);
    charDirect[1] = (int)(charDirect[1] * g);
    charDirect[2] = (int)(charDirect[2] * b);
    charDirect2[0] = (int)(charDirect2[0] * r);
    charDirect2[1] = (int)(charDirect2[1] * g);
    charDirect2[2] = (int)(charDirect2[2] * b);
}

void lightResetOptionalParams()
{
    float k = 0.8f;
    charAmbient[0] = scene.colB[0];
    charAmbient[1] = scene.colB[1];
    charAmbient[2] = scene.colB[2];
    charAmbient[3] = scene.colB[3];
    charDirect[0] = scene.colA[0];
    charDirect[1] = scene.colA[1];
    charDirect[2] = scene.colA[2];
    charDirect[3] = scene.colA[3];
    charDirect2[0] = (int)(scene.ambient[0] * k);
    charDirect2[1] = (int)(scene.ambient[1] * k);
    charDirect2[2] = (int)(scene.ambient[2] * k);
    charDirect2[3] = scene.colA[3];
    charScaleB = 1.0f;
    charScaleG = 1.0f;
    charScaleR = 1.0f;
    if (interfaceMode >= 10)
        interfaceMode -= 10;
    charDirectDir = scene.dirA;
    charDirectDir2 = scene.dirB;
    ambientOnly = 0;
    disableVolumetricLighting = 0;
}

static inline void lightUnlink(Light *l)
{
    if (l->prev)
        l->prev->next = l->next;
    if (l->next)
        l->next->prev = l->prev;
}

void findLightsAtPoint(Point3 pos, Light **out, int max)
{
    int n = 0;
    int x0 = ((int)pos.y + 0x2BD4) >> 8;
    int x1 = ((int)pos.y + 0x2E2C) >> 8;
    int y0 = ((int)pos.x + 0x2BD4) >> 8;
    int y1 = ((int)pos.x + 0x2E2C) >> 8;
    x0 = x0 >= 0 ? x0 : 0;
    y0 = y0 >= 0 ? y0 : 0;
    y1 = y1 >= 0x5A ? 0x59 : y1;
    x1 = x1 >= 0x5A ? 0x59 : x1;
    for (int cy = x0; cy <= x1; cy++) {
        for (int cx = y0; cx <= y1; cx++) {
            for (Light *l = lightGrid[cy * 0x5A + cx]; l; l = l->next) {
                float r = l->radius;
                if (l->x + r < pos.x || pos.x < l->x - r)
                    continue;
                if (l->y + r < pos.y || pos.y < l->y - r)
                    continue;
                if (l->z + r < pos.z || pos.z < l->z - r)
                    continue;
                if (n < max - 1 && l->mode == interfaceMode)
                    out[n++] = l;
            }
        }
    }
    out[n] = 0;
}

void findLightsInBox_forWorld(Box box, Light **out, int max)
{
    int n = 0;
    int x0 = ((int)box.min.y + 0x2BD4) >> 8;
    int x1 = ((int)box.max.y + 0x2E2C) >> 8;
    int y0 = ((int)box.min.x + 0x2BD4) >> 8;
    int y1 = ((int)box.max.x + 0x2E2C) >> 8;
    x0 = x0 >= 0 ? x0 : 0;
    y0 = y0 >= 0 ? y0 : 0;
    y1 = y1 >= 0x5A ? 0x59 : y1;
    x1 = x1 >= 0x5A ? 0x59 : x1;
    for (int cy = x0; cy <= x1; cy++) {
        for (int cx = y0; cx <= y1; cx++) {
            for (Light *l = lightGrid[cy * 0x5A + cx]; l; l = l->next) {
                float r = l->worldRadius;
                if (r == 0.0f)
                    continue;
                if (l->x + r < box.min.x || box.max.x < l->x - r)
                    continue;
                if (l->y + r < box.min.y || box.max.y < l->y - r)
                    continue;
                if (l->z + r < box.min.z || box.max.z < l->z - r)
                    continue;
                if (n < max - 1 && l->mode == interfaceMode)
                    out[n++] = l;
            }
        }
    }
    out[n] = 0;
}

Light::~Light()
{
    lightUnlink(this);
    prev = 0;
    next = 0;
}

static inline void lightLink(Light *l)
{
    int cx = ((int)l->x + 0x2D00) >> 8;
    int cy = ((int)l->y + 0x2D00) >> 8;
    Light *slot;
    if ((unsigned)cx < 0x5A && cy >= 0 && cy < 0x5A)
        slot = (Light *)&lightGrid[cy * 0x5A + cx];
    else
        slot = (Light *)&offTheGrid_00486848;
    l->next = slot->next;
    l->prev = slot;
    slot->next = l;
    if (l->next)
        l->next->prev = l;
}

void lightAdd(Light *l)
{
    lightUnlink(l);
    int cx = ((int)l->x + 0x2D00) >> 8;
    int cy = ((int)l->y + 0x2D00) >> 8;
    l->prev = 0;
    l->next = 0;
    Light *slot;
    if ((unsigned)cx < 0x5A && cy >= 0 && cy < 0x5A)
        slot = (Light *)&lightGrid[cy * 0x5A + cx];
    else
        slot = (Light *)&offTheGrid_00486848;
    l->next = slot->next;
    l->prev = slot;
    slot->next = l;
    if (l->next)
        l->next->prev = l;
}

void lightActivate(Light *l)
{
    lightUnlink(l);
    int cx = ((int)l->x + 0x2D00) >> 8;
    int cy = ((int)l->y + 0x2D00) >> 8;
    l->prev = 0;
    l->next = 0;
    Light *slot;
    if ((unsigned)cx < 0x5A && cy >= 0 && cy < 0x5A)
        slot = (Light *)&lightGrid[cy * 0x5A + cx];
    else
        slot = (Light *)&offTheGrid_00486848;
    l->next = slot->next;
    l->prev = slot;
    slot->next = l;
    if (l->next)
        l->next->prev = l;
}

void lightDeactivate(Light *l)
{
    lightUnlink(l);
    l->prev = 0;
    l->next = 0;
}

void lightUpdatePosition(Light *l)
{
    if (l->prev) {
        lightUnlink(l);
        lightLink(l);
    }
}

void lightGetAmbient(short *out)
{
    out[0] = scene.ambient[0];
    out[1] = scene.ambient[1];
    out[2] = scene.ambient[2];
    out[3] = scene.ambient[3];
}

void lightSetCharLightBoost(float)
{
}

void lightDisableVolumetricLighting()
{
    disableVolumetricLighting = 1;
}

void lightSetAmbientOffset(short *offset)
{
    charAmbient[0] = maxInt(scene.ambient[0] + offset[0], 0);
    charAmbient[1] = maxInt(scene.ambient[1] + offset[1], 0);
    charAmbient[2] = maxInt(scene.ambient[2] + offset[2], 0);
    charAmbient[3] = maxInt(scene.ambient[3] + offset[3], 0);
}

void lightSetAmbientColor(short *color)
{
    charAmbient[0] = color[0];
    charAmbient[1] = color[1];
    charAmbient[2] = color[2];
    charAmbient[3] = color[3];
}

void lightSetAmbientOnly()
{
    charDirect[0] = charDirect[1] = charDirect[2] = charDirect[3] = 0;
    charDirect2[0] = charDirect2[1] = charDirect2[2] = charDirect2[3] = 0;
    ambientOnly = 1;
}

void lightClear()
{
    interfaceMode = 0;
    lightGlobalCharLightScale(1.0f);
}

void lightPopSceneLights()
{
    if (interfaceMode > 0) {
        interfaceMode--;
        scene = savedScene;
        transformSceneLightTask();
    }
}

void lightSetPrimaryDirectional(Point3 dir, short *color)
{
    charDirect[0] = color[0];
    charDirect[1] = color[1];
    charDirect[2] = color[2];
    charDirect[3] = color[3];
    matTransform34Vec(&charDirectDir, &worldCameraMatrix, &dir);
    charDirectDir.z = -charDirectDir.z;
}

void lightSetSecondaryDirectional(Point3 dir, short *color)
{
    charDirect2[0] = color[0];
    charDirect2[1] = color[1];
    charDirect2[2] = color[2];
    charDirect2[3] = color[3];
    matTransform34Vec(&charDirectDir2, &worldCameraMatrix, &dir);
    charDirectDir2.z = -charDirectDir2.z;
}

void lightDisableLocalLights()
{
    interfaceMode += 10;
}

void lightGlobalCharLightScale(float scale)
{
    globalCharLightScale = scale;
}

// Writes the light block of an object that is lit by the ambient light alone: `level` for the first of the four lights, nothing for the others.
void lightSetupAmbientWorld(Packet *pkt, int level)
{
    unsigned *p = pkt->cur;
    *p++ = 0x6D048000;
    p[8] = 0x1400000E;
    p[9] = 0x6C06C000;
    p[34] = 0x14000004;
    pkt->cur = p + 35;
    short *color = (short *)p;
    float *row = (float *)(p + 10);
    color[0] = level;
    color[1] = level;
    color[2] = level;
    color[3] = 0;
    row[0] = 1.0f;
    row[4] = 0.0f;
    row[8] = 0.0f;
    row[12] = 0.0f;
    row[16] = 1e+21f;
    row[20] = -1.0f;
    for (int i = 1; i < 4; i++) {
        color[i * 4 + 0] = 0;
        color[i * 4 + 1] = 0;
        color[i * 4 + 2] = 0;
        color[i * 4 + 3] = 0;
        row[i] = 1.0f;
        row[i + 4] = 0.0f;
        row[i + 8] = 0.0f;
        row[i + 12] = 0.0f;
        row[i + 16] = 0.0f;
        row[i + 20] = 0.0f;
    }
}

void lightSetupAmbientAndDirOnly(Packet *pkt, Point3 pos, float scale)
{
    unsigned *p = pkt->cur;
    *p++ = 0x6C03C000;
    p[12] = 0x14000010;
    p[13] = 0x6D058000;
    int r = charAmbient[0];
    ((short *)p)[44] = r;
    int g = charAmbient[1];
    ((short *)p)[45] = g;
    int b = charAmbient[2];
    ((short *)p)[46] = b;
    int a = charAmbient[3];
    ((short *)p)[47] = a;
    p[24] = 0x14000024;
    pkt->cur = p + 25;
    unsigned *w = p;
    short *base = (short *)(p + 14);
    short *s = base;
    int i = 1;
    do {
        i--;
        s[0] = 0;
        s[1] = 0;
        s[2] = 0;
        s[3] = 0;
        s += 4;
        w[0] = 0;
        w[4] = 0;
        w[8] = 0;
        w++;
    } while (i >= 0);
    base[8] = charDirect2[0];
    ((float *)p)[2] = charDirectDir2.x;
    base[9] = charDirect2[1];
    ((float *)p)[6] = charDirectDir2.y;
    base[10] = charDirect2[2];
    ((float *)p)[10] = charDirectDir2.z;
    base[11] = charDirect2[3];
    ((float *)p)[3] = scene.dirA.x;
    ((float *)p)[7] = scene.dirA.y;
    ((float *)p)[11] = scene.dirA.z;
    float k = worldQueryLightMap(world, pos) * scale;
    base[12] = (int)(charDirect[0] * k);
    base[13] = (int)(charDirect[1] * k);
    base[14] = (int)(charDirect[2] * k);
    base[15] = (int)(charDirect[3] * k);
}

void lightSetupAmbientOnly(Packet *pkt)
{
    unsigned *p = pkt->cur;
    *p++ = 0x6C03C000;
    p[12] = 0x14000010;
    p[13] = 0x6D058000;
    int r = charAmbient[0];
    ((short *)p)[44] = r;
    int g = charAmbient[1];
    ((short *)p)[45] = g;
    int b = charAmbient[2];
    ((short *)p)[46] = b;
    int a = charAmbient[3];
    ((short *)p)[47] = a;
    p[24] = 0x14000024;
    pkt->cur = p + 25;
    unsigned *w = p;
    short *s = (short *)(p + 14);
    int i = 3;
    do {
        i--;
        s[0] = 0;
        s[1] = 0;
        s[2] = 0;
        s[3] = 0;
        s += 4;
        w[0] = 0;
        w[4] = 0;
        w[8] = 0;
        w++;
    } while (i >= 0);
}

void lightSetupNonDirectionalDirectional(Packet *pkt)
{
    unsigned *p = pkt->cur;
    *p++ = 0x6C03C000;
    p[12] = 0x14000010;
    p[13] = 0x6D058000;
    int r = charDirect[0];
    ((short *)p)[44] = r;
    int g = charDirect[1];
    ((short *)p)[45] = g;
    int b = charDirect[2];
    ((short *)p)[46] = b;
    int a = charDirect[3];
    ((short *)p)[47] = a;
    p[24] = 0x14000024;
    pkt->cur = p + 25;
    unsigned *w = p;
    short *s = (short *)(p + 14);
    int i = 3;
    do {
        i--;
        s[0] = 0;
        s[1] = 0;
        s[2] = 0;
        s[3] = 0;
        s += 4;
        w[0] = 0;
        w[4] = 0;
        w[8] = 0;
        w++;
    } while (i >= 0);
}
