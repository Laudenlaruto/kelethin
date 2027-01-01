// VIAtmosphere::RenderStars.
#include "../ptrint.h"
#include "vicamera.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "viscene.h"
#include "viatmosphere.h"
#include "vibillboard.h"

#define RANDOM_BYTE() ((rand() * 131) & 0xFF)
#define RANDOM_SIGNED() (((float)rand() - (float)rand()) * (1.0f / 2147483648.0f))

void VIAtmosphere::RenderStars(VIScene &scene, VICamera &camera)
{
    VIBillboard *billboard = 0;
    VIRaster *raster = scene.raster;
    int i;
    float light;

    if (starLight > 0.0f) {
        raster->SetFog(0, 0.0f, 0.0f, VIColor32F(0.0f, 0.0f, 0.0f, 0.0f));
        raster->SetMaterial(starMaterial);
        if (shootingDelay <= 0.0f) {
            if (shooting == 0.0f) {
                float angle = RANDOM_BYTE() * 3.9f * (3.1415926f * (1.0f / 255.0f));
                shootingFrom.x = sinf(angle) * 100.0f;
                shootingFrom.y = 100.0f;
                shootingFrom.z = cosf(angle) * 100.0f;
                angle = RANDOM_BYTE() * 3.9f * (3.1415926f * (1.0f / 255.0f));
                shootingTo.x = sinf(angle) * 100.0f;
                shootingTo.y = 0.0f;
                shootingTo.z = cosf(angle) * 100.0f;
                shooting = 0.00001f;
            }
            if (shooting > 0.0f) {
                shooting += time * 0.2f;
                light = RANDOM_SIGNED() * 0.3f + 0.7f;
                if (shooting < 0.2f)
                    light *= shooting * 5.0f;
                else
                    light *= 1.0f - (shooting - 0.2f) * 1.25f;
                raster->BeginBillboards(&billboard, 1);
                billboard->position = shootingTo;
                billboard->position -= shootingFrom;
                billboard->position *= shooting;
                billboard->position += shootingFrom;
                light = LESSER(GREATER(light, 0.0f), 1.0f);
                billboard->flags = 0;
                billboard->width = 0.5f;
                billboard->height = 0.5f;
                billboard->color = VIColor32F(light, light, light, 1.0f);
                raster->EndBillboards();
                billboard = 0;
                if (shooting >= 1.0f) {
                    shooting = 0.0f;
                    shootingDelay = (rand() & 15) + 10;
                }
            }
        } else {
            shootingDelay -= time;
        }
        int left = 128;
        int count;
        int phase = (signed char)(int)twinkle;
        twinkle += time * 15.0f;
        if (twinkle > 32.0f)
            twinkle -= 32.0f;
        for (i = 0; i < 128; i++) {
            light = twinkles[(phase + starPhases[i]) & 31] * starLight;
            if (!billboard)
                count = raster->BeginBillboards(&billboard, left);
            VIVect4 *star = &stars[i];
            billboard->position.x = star->x;
            billboard->position.y = star->y;
            billboard->position.z = star->z;
            billboard->flags = 0;
            billboard->width = star->w;
            billboard->height = star->w;
            billboard->color = VIColor32F(light, light, light, 1.0f);
            billboard++;
            left--;
            if (--count == 0) {
                raster->EndBillboards();
                billboard = 0;
            }
        }
        if (billboard) {
            raster->EndBillboards();
            billboard = 0;
        }
    }
    if (brightStarLight > 0.0f) {
        raster->SetFog(0, 0.0f, 0.0f, VIColor32F(0.0f, 0.0f, 0.0f, 0.0f));
        raster->SetMaterial(brightStarMaterial);
        int left = 14;
        int count;
        for (i = 0; i < 14; i++) {
            VIVect4 *star = &brightStars[i];
            if (!billboard)
                count = raster->BeginBillboards(&billboard, left);
            billboard->position.x = star->x;
            billboard->position.y = star->y;
            billboard->position.z = star->z;
            billboard->flags = 0;
            billboard->width = star->w;
            billboard->height = star->w;
            float light = LESSER(brightStarLight * 0.45f, 0.15f);
            billboard->color = VIColor32F(light, light, light, 1.0f);
            billboard++;
            left--;
            if (--count == 0) {
                raster->EndBillboards();
                billboard = 0;
            }
        }
        if (billboard) {
            raster->EndBillboards();
            billboard = 0;
        }
    }
}
