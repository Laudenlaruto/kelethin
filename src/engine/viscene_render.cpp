// VIScene::Render: one picture of the world.
#define VIMATRIX44_CTOR
#include "viscene.h"
#include "vicamera.h"
#include "viraster_class.h"

class VIScene;

int VITrailFxRender(long time, VIRaster &raster, VICamera &camera);

int VIScene::Render(VICamera &camera)
{
    VIMatrix44 unused;
    VISceneRendVars vars;
    VITerrainProfileBlend blend;
    if (!raster)
        return -1;
    raster->SetTime(time);
    ClearShadowQueue();
    raster->SetProjection(camera.viewToClip);
    CalcOutdoorsIntensity(camera);
    raster->SetStaticLighting(VIColor32F(0.0f, 0.0f, 0.0f, 1.0f));
    atmosphere.Update(*this, camera, time, hour, soundTrack.outdoors);
    if (floraMode == 1 && flora.Update(camera.location) < 0)
        return -1;
    unsigned int env = GetEnvFlags(camera.location);
    world.CalcProfileBlend(camera.location, blend);
    SetupTimeOfDay(camera, blend, env);
    atmosphere.RenderSky(*this, camera);
    SetupTimeOfDayFog(blend, env);
    raster->SetModelView(camera.worldToView);
    clip.Reset();
    display.Init(1000);
    vars.camera = &camera;
    vars.scene = this;
    vars.world = 0;
    vars.clip = &clip;
    vars.raster = raster;
    vars.numCorners = 0;
    vars.corners = 0;
    vars.numPlanes = 0;
    vars.planes = 0;
    vars.depth = 0;
    vars.byPortals = !(flags & 1);
    vars.zone = -1;
    float farClip;
    if (camera.farClip <= 500.0f)
        farClip = camera.farClip;
    else
        farClip = 500.0f;
    vars.farClip = farClip;
    if (!vars.byPortals) {
        if (world.RenderByFrustum(vars) < 0)
            return -1;
    } else {
        if (world.RenderByPortals(vars) < 0)
            return -1;
    }
    RenderDeferredList(camera, 0, 1);
    if (floraMode == 1)
        flora.Render(camera);
    RenderDeferredList(camera, 1, 0);
    stamp++;
    if (sound) {
        UpdateSoundEmitters(camera);
        soundStamp++;
    }
    VINameSprite::RasterDeferred(*raster);
    raster->SetModelView(camera.worldToView);
    particles.Render(time, *raster);
    raster->SetModelView(camera.worldToView);
    RenderShadows();
    spellEffects.Process();
    raster->EnableAllLights(0);
    VITrailFxRender(time, *raster, camera);
    atmosphere.RenderWeather(*this, camera);
    raster->SetStaticLighting(VIColor32F(0.0f, 0.0f, 0.0f, 1.0f));
    return 0;
}
