// VIScene: the light, the fog and the sky at a time of the day.
#define VISPHERE_CTOR
#define VIATMOSPHERE_INTENSITY
#define VIEMITTERQUERY_ENTRIES
#define VIPOINTLIGHT_GETCOLOR
#include "viscene.h"
#include "vicamera.h"
#include "viraster_class.h"

inline double Abs(double x) { return x < 0.0 ? -x : x; }

int VIScene::InitTimeOfDay()
{
    int i;

    hours[0].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[1].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[2].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[3].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[4].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[5].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[6].ambient[0] = VIColor32(85, 85, 85, 0);
    hours[7].ambient[0] = VIColor32(85, 85, 85, 0);
    hours[8].ambient[0] = VIColor32(95, 95, 95, 0);
    hours[9].ambient[0] = VIColor32(100, 100, 100, 0);
    hours[10].ambient[0] = VIColor32(100, 100, 100, 0);
    hours[11].ambient[0] = VIColor32(102, 102, 102, 0);
    hours[12].ambient[0] = VIColor32(102, 102, 102, 0);
    hours[13].ambient[0] = VIColor32(100, 100, 100, 0);
    hours[14].ambient[0] = VIColor32(100, 100, 100, 0);
    hours[15].ambient[0] = VIColor32(100, 100, 100, 0);
    hours[16].ambient[0] = VIColor32(95, 95, 95, 0);
    hours[17].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[18].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[19].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[20].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[21].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[22].ambient[0] = VIColor32(75, 75, 100, 0);
    hours[23].ambient[0] = VIColor32(75, 75, 100, 0);

    hours[0].sun[0] = VIColor32(70, 0, 190, 0);
    hours[1].sun[0] = VIColor32(80, 0, 220, 0);
    hours[2].sun[0] = VIColor32(85, 0, 240, 0);
    hours[3].sun[0] = VIColor32(90, 0, 255, 0);
    hours[4].sun[0] = VIColor32(120, 55, 240, 0);
    hours[5].sun[0] = VIColor32(170, 55, 240, 0);
    hours[6].sun[0] = VIColor32(255, 175, 55, 0);
    hours[7].sun[0] = VIColor32(255, 210, 100, 0);
    hours[8].sun[0] = VIColor32(255, 248, 160, 0);
    hours[9].sun[0] = VIColor32(255, 250, 200, 0);
    hours[10].sun[0] = VIColor32(255, 250, 210, 0);
    hours[11].sun[0] = VIColor32(255, 250, 230, 0);
    hours[12].sun[0] = VIColor32(255, 250, 240, 0);
    hours[13].sun[0] = VIColor32(255, 250, 230, 0);
    hours[14].sun[0] = VIColor32(255, 250, 210, 0);
    hours[15].sun[0] = VIColor32(255, 250, 200, 0);
    hours[16].sun[0] = VIColor32(255, 248, 160, 0);
    hours[17].sun[0] = VIColor32(255, 210, 100, 0);
    hours[18].sun[0] = VIColor32(255, 175, 55, 0);
    hours[19].sun[0] = VIColor32(170, 55, 240, 0);
    hours[20].sun[0] = VIColor32(120, 55, 240, 0);
    hours[21].sun[0] = VIColor32(90, 0, 255, 0);
    hours[22].sun[0] = VIColor32(85, 0, 240, 0);
    hours[23].sun[0] = VIColor32(80, 0, 220, 0);

    for (i = 0; i < 24; i++)
        hours[i].fog[0] = hours[i].sun[0];
    for (i = 0; i < 24; i++) {
        hours[i].ambient[1] = hours[i].ambient[0];
        hours[i].ambient[1] *= 0.9f;
        hours[i].ambient[1].g = hours[i].ambient[1].b = hours[i].ambient[1].r;
        float noon = Abs((i - 12) / 12.0f);
        float light = (1.0f - noon) * 0.7f;
        light = light > 0.2f ? light : 0.2f;
        hours[i].sun[1] = VIColor32F(0.0f, 0.0f, 0.0f, 0.0f);
        hours[i].fog[1] = VIColor32F(light, light, light, 0.0f);
    }
    for (i = 0; i < 24; i++) {
        float angle = i * (1.0f / 24.0f * 360.0f);
        angle = angle * (3.1415927f / 180.0f);
        float s = sinf(angle);
        float c = cosf(angle);
        hours[i].sunDirection.Set(-s, c, 0.0f);
    }
    hour = 10.0f;
    return 0;
}

int VIScene::SetupTimeOfDayLights(VICamera &camera, VITerrainProfileBlend &blend)
{
    VIColor32F ambient;
    VIEmitterQuery query;
    VISphere sphere;
    VISceneEmitterQueryVars vars;
    VIRasterPointLight light;
    VIRasterDirLight sun;
    VIColor32F color[2];
    float overcast = atmosphere.GetOvercastInterp();
    int from = (int)hour;
    int to = from + 1;
    if (to == 24)
        to = 0;
    float t = hour - from;
    float density = world.profiles[blend.profiles[0]].density * blend.weights[0];
    density += world.profiles[blend.profiles[1]].density * blend.weights[1];
    density += world.profiles[blend.profiles[2]].density * blend.weights[2];
    density += world.profiles[blend.profiles[3]].density * blend.weights[3];
    float amount = overcast * density;
    color[0] = hours[to].ambient[0];
    color[0].ScaleAbout(hours[from].ambient[0], t);
    color[1] = hours[to].ambient[1];
    color[1].ScaleAbout(hours[from].ambient[1], t);
    ambient = color[1];
    ambient.ScaleAbout(color[0], amount);
    raster->SetAmbient(ambient);
    raster->EnableAmbient(1);

    color[0] = hours[to].sun[0];
    color[0].ScaleAbout(hours[from].sun[0], t);
    color[1] = hours[to].sun[1];
    color[1].ScaleAbout(hours[from].sun[1], t);
    sun.color = color[1];
    sun.color.ScaleAbout(color[0], amount);
    sun.direction = hours[to].sunDirection;
    sun.direction -= hours[from].sunDirection;
    sun.direction *= t;
    sun.direction += hours[from].sunDirection;
    sun.direction.Normalize();
    float lightning;
    if (atmosphere.GetLightning(&lightning)) {
        VIColor32F flash = sun.color;
        flash.r += (1.0f - flash.r) * (lightning * 0.9f) * soundTrack.outdoors;
        flash.g += (1.0f - flash.g) * (lightning * 0.9f) * soundTrack.outdoors;
        flash.b += (1.0f - flash.b) * lightning * soundTrack.outdoors;
        sun.color = flash;
        sun.direction = hours[10].sunDirection;
    }
    raster->SetSunLight(camera.worldToView, sun);
    raster->EnableSunLight(1);
    sunColor = sun.color;
    raster->EnableAllDirLights(0);

    if (raster->MaxPointLights() > 0) {
        for (int i = 0; i < raster->MaxPointLights(); i++)
            raster->EnablePointLight(i, 0);
        raster->EnableTessellation(0);
        if (personalLightMode < 2) {
            float step = time - lightTime > 0 ? (time - lightTime) * 0.002f : 0.0f;
            if (personalLightMode == VIPERSONALLIGHT_ON || hour < 6.0f || hour > 16.0f || (atmosphere.Intensity() > 0.0f && soundTrack.outdoors > 0.05f && overcast > 0.5f))
                lightReach += step;
            else
                lightReach -= step;
            float reach = lightReach > 0.0f ? lightReach : 0.0f;
            reach = reach > lightRange ? lightRange : reach;
            lightReach = reach;
            if (lightReach > 0.0f) {
                light.location = lightPosition;
                light.range = lightReach;
                light.color = lightColor;
                raster->SetPointLight(0, camera.worldToView, light);
                raster->EnablePointLight(0, 1);
                raster->EnableTessellation(1);
            }
            lightTime = time;
        }
        if (raster->MaxPointLights() >= 2) {
            query.Init(raster->MaxPointLights() - 1, VISPRITE_POINT_LIGHT);
            vars.pass = 0;
            vars.scene = this;
            vars.camera = &camera;
            vars.sphere.c = camera.location;
            vars.sphere.r = 500.0f;
            vars.query = &query;
            if (world.QueryEmitters(vars) < 0)
                return -1;
            int n = 1;
            for (int i = query.Begin(); i != query.End(); i = query.Next(i)) {
                VIPointLight *sprite = (VIPointLight *)sprites[query[i].sprite];
                light.location.Set(0.0f, 0.0f, 0.0f);
                light.range = sprite->sphere.r;
                light.color = sprite->GetColor();
                raster->SetPointLight(n, query[i].world, light);
                raster->EnablePointLight(n, 1);
                n++;
            }
        }
        stamp++;
    }
    return 0;
}

int VIScene::SetupTimeOfDayFog(VITerrainProfileBlend &blend, unsigned int flags)
{
    VIColor32F color;
    VIColor32F fog[2];
    float nearClip, farClip;
    VIColor32F tint;
    float overcast = atmosphere.GetOvercastInterp();
    int from = (int)hour;
    int to = from + 1;
    if (to == 24)
        to = 0;
    float t = hour - from;
    CalcTimeOfDayClipPlanes(blend, nearClip, farClip);
    if (flags & 1) {
        tint = sunColor;
        tint.Max(0.4f);
        color.Set(0.0f, tint.g * 0.5f, tint.b, tint.a);
        nearClip = 0.0f;
        farClip = farClip < 20.0f ? farClip : 20.0f;
    } else if (flags & 4) {
        color.Set(1.0f, 0.0f, 0.0f, 1.0f);
        nearClip = 0.0f;
        farClip = farClip < 20.0f ? farClip : 20.0f;
    } else if (flags & 2) {
        tint = sunColor;
        tint.Max(0.4f);
        color.Set(0.18f, 0.56f, 0.313f, 1.0f);
        color *= tint;
        nearClip = 0.0f;
        farClip = farClip < 20.0f ? farClip : 20.0f;
    } else if (flags & 8) {
        tint = sunColor;
        tint.Max(0.4f);
        color = VIColor32(70, 65, 50);
        color *= tint;
        nearClip = 0.0f;
        farClip = farClip < 5.0f ? farClip : 5.0f;
    } else {
        tint.Mul(world.profiles[blend.profiles[0]].color, blend.weights[0]);
        tint.AddScaled(world.profiles[blend.profiles[1]].color, blend.weights[1]);
        tint.AddScaled(world.profiles[blend.profiles[2]].color, blend.weights[2]);
        tint.AddScaled(world.profiles[blend.profiles[3]].color, blend.weights[3]);
        fog[0] = hours[to].fog[0];
        fog[0].ScaleAbout(hours[from].fog[0], t);
        fog[1] = hours[to].fog[1];
        fog[1].ScaleAbout(hours[from].fog[1], t);
        color = fog[1];
        color.ScaleAbout(fog[0], overcast);
        color *= tint;
    }
    farClip = farClip > usedNear[1] ? usedNear[1] : farClip;
    raster->SetFog(1, nearClip, farClip, color);
    return 0;
}

int VIScene::SetupTimeOfDaySky(VITerrainProfileBlend &blend)
{
    VIColor32F color;
    VIColor32 skyColor;
    VIColor32F tint;
    VIColor32 unused;
    VIColor32F fog[2];
    float overcast = atmosphere.GetOvercastInterp();
    int from = (int)hour;
    int to = from + 1;
    if (to == 24)
        to = 0;
    float t = hour - from;
    tint.Mul(world.profiles[blend.profiles[0]].color, blend.weights[0]);
    tint.AddScaled(world.profiles[blend.profiles[1]].color, blend.weights[1]);
    tint.AddScaled(world.profiles[blend.profiles[2]].color, blend.weights[2]);
    tint.AddScaled(world.profiles[blend.profiles[3]].color, blend.weights[3]);
    fog[0] = hours[to].fog[0];
    fog[0].ScaleAbout(hours[from].fog[0], t);
    fog[1] = hours[to].fog[1];
    fog[1].ScaleAbout(hours[from].fog[1], t);
    color = fog[1];
    color.ScaleAbout(fog[0], overcast);
    color *= tint;
    skyColor = color;
    atmosphere.SetSkyColor(*this, skyColor);
    float lavastorm = world.profiles[blend.profiles[0]].lavastorm * blend.weights[0];
    lavastorm += world.profiles[blend.profiles[1]].lavastorm * blend.weights[1];
    lavastorm += world.profiles[blend.profiles[2]].lavastorm * blend.weights[2];
    lavastorm += world.profiles[blend.profiles[3]].lavastorm * blend.weights[3];
    atmosphere.SetLavastormIntensity(lavastorm);
    return 0;
}

int VIScene::SetupTimeOfDay(VICamera &camera, VITerrainProfileBlend &blend, unsigned int flags)
{
    SetupTimeOfDayLights(camera, blend);
    SetupTimeOfDayFog(blend, flags);
    SetupTimeOfDaySky(blend);
    return 0;
}
