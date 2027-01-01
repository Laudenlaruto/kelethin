// srs/VILightning: the shape of a bolt, and drawing one.
#include "../ptrint.h"
#include "vilightning.h"
#include "viraster_class.h"

extern "C" int rand(void);

inline void VIBoltHarmonic::GenerateSamples(int set)
{
    for (int i = 0; i < 17; i++) {
        VIVect3 *sample = &samples[set][i];
        sample->x = (((rand() / 131) & 0xFF) - 127) * (1.0f / 128.0f) * size;
        sample->y = (((rand() / 131) & 0xFF) - 127) * (1.0f / 128.0f) * size;
        sample->z = 0.0f;
    }
}

inline void VIBoltHarmonic::Init(float newSpeed, float newSize)
{
    count = 3;
    phase = 0.0f;
    speed = newSpeed;
    size = newSize;
    GenerateSamples(0);
    GenerateSamples(1);
}

void VIBoltHarmonic::Update(int time)
{
    float seconds = time * 0.001f;
    if (phase >= 1.0f) {
        phase = 0.0f;
        for (int i = 0; i < 17; i++)
            samples[0][i] = samples[1][i];
        GenerateSamples(1);
    } else {
        phase += seconds * speed;
        phase = LESSER(phase, 1.0f);
    }
}

void VIBolt::Reset()
{
    harmonics[0].Init(0.64f, 0.57f);
    harmonics[1].Init(10.24f, 0.15f);
    harmonics[2].Init(44.0f, 0.08f);
}

void VIBolt::Update(int time, VIVect3 &from, VIVect3 &to, VIMatrix44 &matrix)
{
    VIVect3 way;
    VIVect3 offset;
    int i;
    int j;

    harmonics[0].Update(time);
    harmonics[1].Update(time);
    harmonics[2].Update(time);
    way = to;
    way -= from;
    for (i = 0; i < 17; i++) {
        float t = i * (1.0f / 16.0f);
        points[i].Set(way.x * t, way.y * t, way.z * t);
        points[i] += from;
    }
    VIVect3 step;
    for (i = 0; i < 4; i++) {
        int first = i * 4;
        int last = first + 4;
        matrix.Mul(harmonics[0].Sample(i), offset);
        way = points[last];
        if (i < 3)
            way += offset;
        way -= points[first];
        for (j = first; j <= last; j++) {
            step = way;
            step *= (float)(j - first) / (float)(last - first);
            step += points[first];
            points[j] = step;
        }
    }
    for (i = 0; i < 8; i++) {
        int first = i * 2;
        int last = first + 2;
        matrix.Mul(harmonics[1].Sample(i), offset);
        way = points[last];
        way += offset;
        way -= points[first];
        for (j = first; j <= last; j++) {
            step = way;
            step *= (float)(j - first) / (float)(last - first);
            step += points[first];
            points[j] = step;
        }
    }
    for (i = 1; i < 16; i++) {
        matrix.Mul(harmonics[2].Sample(i), offset);
        points[i] += offset;
    }
}

void VILightning::RenderBoltVertices(VIRaster &raster, VIVect3 *points, int age)
{
    float shade = age * 0.33333333f;
    raster.Color(VIColor32F(color.r * shade * brightness, color.g * shade * brightness, color.b * shade * brightness, 1.0f));
    VIVect3 at;
    VIVect3 side;
    for (int i = 0; i < 4; i++) {
        int j;
        switch (i) {
        case 0:
            side.Set(0.0f, 0.04f, 0.0f);
            break;
        case 1:
            side.Set(0.0f, -0.04f, 0.0f);
            break;
        case 2:
            at.Set(0.04f, 0.0f, 0.0f);
            matrix.Mul(at, side);
            break;
        case 3:
            side.x = -side.x;
            side.y = -side.y;
            side.z = -side.z;
            break;
        }
        raster.BeginTriStrip();
        at = points[0];
        raster.UV(VIVect2(0.0f, 1.0f));
        raster.Vertex(at);
        raster.UV(VIVect2(0.0f, 0.0f));
        raster.Vertex(at);
        for (j = 1; j < 9; j++) {
            float u = j;
            at = points[j];
            raster.UV(VIVect2(u, 1.0f));
            raster.Vertex(at - side);
            raster.UV(VIVect2(u, 0.0f));
            raster.Vertex(at + side);
        }
        raster.EndTriStrip();
        raster.BeginTriStrip();
        at = points[8];
        raster.UV(VIVect2(0.0f, 1.0f));
        raster.Vertex(at - side);
        raster.UV(VIVect2(0.0f, 0.0f));
        raster.Vertex(at + side);
        for (j = 8; j < 17; j++) {
            at = points[j];
            if (j == 16) {
                raster.UV(VIVect2(8.0f, 1.0f));
                raster.Vertex(at);
                raster.UV(VIVect2(8.0f, 0.0f));
                raster.Vertex(at);
            } else {
                float u = j - 8;
                raster.UV(VIVect2(u, 1.0f));
                raster.Vertex(at - side);
                raster.UV(VIVect2(u, 0.0f));
                raster.Vertex(at + side);
            }
        }
        raster.EndTriStrip();
    }
}
