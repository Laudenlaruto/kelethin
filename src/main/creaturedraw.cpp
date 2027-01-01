// Creature::draw (main/Creature), on its own.
#include "gameobject.h"
#include "creature.h"
#include "list.h"
#include "vec.h"

// Draws the creature with its glows, flashes, spells and shadow: `extra`, if there is one, is the model the shadow is taken from. The colours of a state
// (frozen, poisoned and so on: timers) are worked out 14 times over, once for each state, as retail does. Returns the record of what was drawn.
_drawRecord *Creature::draw(_modelHeader *model, _texture *texture, _modelHeader *extra)
{
    static short flashColor[4] = {255, 255, 255, 0};
    static char *lightTags[2] = {"light1", "light2"};
    Matrix34 mat;
    Point3 at = pos;
    at.z = f3C;
    int state = 0;
    if (bodyOffset != 0.0f) {
        at.x += icos(heading) * bodyOffset;
        at.y += isin(heading) * bodyOffset;
    }
    matMakeTransYawScale(&mat, at, heading + 0x4000, speedScale);
    float halfHeight = height * 0.5f;
    Point3 drawAt(at.x, at.y, at.z + halfHeight);
    if (flags & 0x100)
        lightSetAmbientColor(flashColor);
    if (flags & 0x2000000)
        lightSetColorScale(0.6f, 0.6f, 0.6f);
    runStandardGlow();
    Point3 ball;
    float strength;
    if (glow.r || glow.g || glow.b || glow.a) {
        int n = modelGetNmShadowPoints(model);
        for (int i = 0; i < n; i++) {
            modelGetShadowPos(model, &animation, pos, heading, i, &ball, &strength, 0, speedScale);
            float size = strength;
            size += isin(frameNm << 10) * 250.0f;
            P_FaceSprite(ball, -12.856f, size, glow.r, glow.g, glow.b, glow.a,
                         haloTexture2, (short)(frameNm << 6), 3);
        }
    }
    if (glow.r2 || glow.g2 || glow.b2 || glow.pad)
        lightSetAmbientOffset(&glow.r2);
    if (flash.flashRed > 0.0f) {
        float f = flash.flashRed;
        if (f > 1.0f)
            f = 1.0f;
        int v = (int)(f * 100.0f);
        short fl[4] = {-v, -v, v, v >> 1};
        lightSetAmbientOffset(fl);
    }
    if (flash.flashBlue > 0.0f) {
        float f = flash.flashBlue;
        if (f > 1.0f)
            f = 1.0f;
        int v = (int)(f * 100.0f);
        short fl[4] = {-v, v >> 1, -v, v >> 1};
        lightSetAmbientOffset(fl);
    }
    if (flash.flashGlow > 0.0f) {
        float f = flash.flashGlow;
        if (f > 1.0f)
            f = 1.0f;
        int n = (int)(f * 3.0f);
        for (int i = 0; i < n; i++) {
            Point3 p = pos;
            p.z += height;
            P_FaceSprite(p, 10.0f, isin(frameNm << 10) * 250.0f + 12000.0f, 0, 0xC8, 0, 0x46,
                         haloTexture1, 0, 0);
        }
    }
    short inner[4] = {0, 0, 0x80, 0x40};
    short outer[4] = {0};
    float scale = 1.0f;
    int offset = 0;
    for (int k = 0; k < 14; k++) {
        if (timers[7]) {
            inner[0] = 0; inner[1] = 0x80; inner[2] = 0; inner[3] = 0x40;
            outer[0] = 0x35; outer[1] = 0x9A; outer[2] = 0x35; outer[3] = 0x16;
            offset = -0x898;
            state = 7;
        } else {
            if (timers[1]) {
                inner[0] = 0; inner[1] = 0; inner[2] = 0x80; inner[3] = 0x40;
                outer[0] = 0x56; outer[1] = 0x7E; outer[2] = 0xFA; outer[3] = 0x23;
                state = 1;
            }
            if (timers[2]) {
                inner[0] = 0x80; inner[1] = 0; inner[2] = 0x80; inner[3] = 0x40;
                outer[0] = 0xFA; outer[1] = 0x7E; outer[2] = 0x56; outer[3] = 0x23;
                state = 2;
            }
            if (timers[5]) {
                inner[0] = 0; inner[1] = 0; inner[2] = 0x4F; inner[3] = 0x28;
                outer[0] = 0x35; outer[1] = 0x4E; outer[2] = 0x9A; outer[3] = 0x16;
                state = 5;
            }
            if (timers[6]) {
                scale = 0.2f;
                inner[0] = 0x7D; inner[1] = 0x64; inner[2] = 0x32; inner[3] = 0x40;
                outer[0] = 0xBB; outer[1] = 0x96; outer[2] = 0x4B; outer[3] = 0x16;
                state = 6;
            }
            if (timers[8]) {
                scale = 0.2f;
                inner[0] = 0x7D; inner[1] = 0x32; inner[2] = 0x32; inner[3] = 0x40;
                outer[0] = 0xFA; outer[1] = 0x4B; outer[2] = 0x4B; outer[3] = 0x16;
                state = 8;
            }
            if (timers[9]) {
                scale = 0.2f;
                inner[0] = 0x32; inner[1] = 0x7D; inner[2] = 0x32; inner[3] = 0x40;
                outer[0] = 0x4B; outer[1] = 0xFA; outer[2] = 0x4B; outer[3] = 0x16;
                state = 9;
            }
            if (timers[10]) {
                scale = 0.2f;
                inner[0] = 0x32; inner[1] = 0x32; inner[2] = 0x7D; inner[3] = 0x40;
                outer[0] = 0x4B; outer[1] = 0x4B; outer[2] = 0xFA; outer[3] = 0x16;
                state = 10;
            }
            if (timers[11]) {
                scale = 0.2f;
                inner[0] = 0x7D; inner[1] = 0x32; inner[2] = 0x7D; inner[3] = 0x40;
                outer[0] = 0xFA; outer[1] = 0x4B; outer[2] = 0xFA; outer[3] = 0x16;
                state = 11;
            }
            if (timers[13]) {
                scale = 0.2f;
                inner[0] = 0x53; inner[1] = 0x21; inner[2] = 0x53; inner[3] = 0x30;
                outer[0] = 0xBB; outer[1] = 0x38; outer[2] = 0xBB; outer[3] = 0x16;
                state = 13;
            }
        }
    }
    if (state) {
        int lim = (int)(scale * 60.0f);
        if (lim >= frameNm - glowFrame) {
            fxRunCreatureGlow(this, model, &animation, pos, heading, &fx, 0.0f, 1.0f, 0.0f,
                              inner, outer, 0, scale, offset);
        } else if (lim >= timers[state]) {
            fxRunCreatureGlow(this, model, &animation, pos, heading, &fx, 0.0f, 1.0f, 0.0f,
                              inner, outer, 2, scale, offset);
        } else {
            fxRunCreatureGlow(this, model, &animation, pos, heading, &fx, 0.0f, 1.0f, 0.0f,
                              inner, outer, 1, scale, offset);
        }
    }
    for (int i = 0; i < 16; i++) {
        if (timers[i]) {
            if (!gameIsPaused() && i != 12)
                timers[i]--;
            short a[4];
            for (int j = 0; j < 4; j++)
                a[j] = (int)ambientOffset[j];
            lightSetAmbientOffset(a);
            break;
        }
    }
    for (ListSafeIterator it(&spells, 0); it.back; it.next())
        ((Spell *)it.back->object)->draw();
    _drawRecord *rec = 0;
    if (!(flags64 & 0x200000)) {
        if (extra)
            rec = modelDrawShadow(extra, 1, &mat, &animation, 0);
        else
            rec = modelDrawShadow(model, 1, &mat, &animation, 0);
    }
    if (flags64 & 0x40000000) {
        int secondary = 1;
        for (int i = 0; i < 2; i++) {
            char *tag = findTagString(lightTags[i], 0);
            if (tag) {
                int az = 0, el = 0, r = 0, g = 0, b = 0;
                strength = 0.0f;
                sscanf(tag, "%d,%d,%d,%d,%d,%f", &az, &el, &r, &g, &b, &strength);
                setDirLight(startHeading + (az << 8), el << 8, r, g, b, strength, secondary);
            }
            secondary = 0;
        }
    }
    rec = modelDraw(model, texture, 1, drawAt, &mat, &animation, activeChunks, rec, 0);
    lightResetOptionalParams();
    flags &= ~0x100;
    return rec;
}
