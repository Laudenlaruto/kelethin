// lightSetupForCharacter (main/Light), on its own.
#include "light.h"
#include "vec.h"

extern "C" int sprintf(char *, const char *, ...);
void fontPrint(int x, int y, char *text, int color);

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// The way from `b` to `a`.
inline void between(Point3 *way, const Point3 &a, const Point3 &b)
{
    way->x = a.x - b.x;
    way->y = a.y - b.y;
    way->z = a.z - b.z;
}

// What the vector unit gets for a character: four directions, one below the other, and five colours: those of the four lights and the ambient one.
struct CharacterLights {
    float dir[3][4];            // 0x00
    unsigned next;              // 0x30
    unsigned unpack;            // 0x34
    short color[5][4];          // 0x38
    unsigned call;              // 0x60
};

// The larger and the smaller of two, by the EE's own instructions, as in lightFloorSprite of the same unit (0x0013DBF0 max.s f1,f1,f8; 0x0013DBF4 min.s f1,f1,f7).
static inline float maxF(float a, float b)
{
#ifdef FAYDARK_PC
    return a > b ? a : b;
#else
    float r;
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
#endif
}

static inline float minF(float a, float b)
{
#ifdef FAYDARK_PC
    return a < b ? a : b;
#else
    float r;
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
#endif
}

// Retail has an object of 16 bytes below best[] and nothing uses it, as in runObjectsTask: a block that never runs, with a text of that size.
static const int debugLights = 0;

// Puts the lights for a character at `pos` into the packet: the two that matter most there (those of lightCharacterShadow, if it has just looked them up),
// the scene's own two and the ambient light.
void lightSetupForCharacter(Packet *pkt, Point3 pos)
{
    if (debugLights) {
        char text[16];
        sprintf(text, "%d", saveValid);
        fontPrint(0, 0, text, 0);
    }
    Light *best[2];
    if (saveValid) {
        saveValid = 0;
        best[0] = saveBestList[0];
        best[1] = saveBestList[1];
    } else {
        Light *found[32];
        findLightsAtPoint(pos, found, 32);
        int first = 0x1000001F;
        int second = 0x1000001F;
        for (int i = 0; found[i]; i++) {
            Light *l = found[i];
            int rank = (int)(distanceSq(pos, *(Point3 *)&l->x) - l->radius * l->radius) << 7 | i;
            int more = first < rank ? rank : first;
            first = first < rank ? first : rank;
            second = second < more ? second : more;
        }
        found[31] = 0;
        best[0] = found[first & 0x1F];
        best[1] = found[second & 0x1F];
    }
    unsigned *p = pkt->cur;
    *p++ = 0x6C03C000;
    short *words = (short *)p;
    int r = charAmbient[0];
    words[44] = r;
    p[12] = 0x14000010;
    int g = charAmbient[1];
    words[45] = g;
    short *color = (short *)(p + 14);
    float *dir = (float *)p;
    int b = charAmbient[2];
    words[46] = b;
    p[13] = 0x6D058000;
    p[24] = 0x14000024;
    int a = charAmbient[3];
    words[47] = a;
    pkt->cur = p + 25;
    int n = 0;
    for (; n < 2; n++) {
        Light *l = best[n];
        if (!l)
            break;
        Point3 way;
        between(&way, *(Point3 *)&l->x, pos);
        float far = way.x * way.x + way.y * way.y + way.z * way.z;
        float inv = 1.0f / sqrtf(far);
        float near = (l->radius * l->radius - far) * l->intensity;
        near = maxF(near, 0.0f);
        near = minF(near, 1.0f);
        way *= inv;
        color[n * 4 + 0] = (int)(l->colR * near * charScaleR);
        color[n * 4 + 1] = (int)(l->colG * near * charScaleG);
        color[n * 4 + 2] = (int)(l->colB * near * charScaleB);
        color[n * 4 + 3] = 0;
        matTransform34Vec(&way, &worldCameraMatrix, &way);
        dir[n] = way.x;
        dir[n + 4] = way.y;
        dir[n + 8] = -way.z;
    }
    for (; n < 2; n++) {
        color[n * 4 + 0] = 0;
        color[n * 4 + 1] = 0;
        color[n * 4 + 2] = 0;
        color[n * 4 + 3] = 0;
        dir[n] = 0.0f;
        dir[n + 4] = 0.0f;
        dir[n + 8] = 0.0f;
    }
    color[8] = charDirect2[0];
    dir[2] = charDirectDir2.x;
    color[9] = charDirect2[1];
    dir[6] = charDirectDir2.y;
    color[10] = charDirect2[2];
    dir[10] = charDirectDir2.z;
    color[11] = charDirect2[3];
    dir[3] = charDirectDir.x;
    dir[7] = charDirectDir.y;
    dir[11] = charDirectDir.z;
    float bright;
    if (world && !interfaceMode && !disableVolumetricLighting)
        bright = worldQueryLightMap(world, pos);
    else
        bright = 1.0f;
    color[12] = (int)(charDirect[0] * bright);
    color[13] = (int)(charDirect[1] * bright);
    color[14] = (int)(charDirect[2] * bright);
    color[15] = (int)(charDirect[3] * bright);
}
