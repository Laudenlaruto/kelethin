// Small accessors of srs/VIAtmosphere.
#include "viatmosphere.h"
#include "viscenefilter.h"

int WeatherFilter::FilterActor(VIScene & a0, ptrint a1)
{
    return 0;
}

float VIAtmosphere::EffectMix() const
{
    return effectMix;
}

void VIAtmosphere::SetEffectMix(float a0)
{
    effectMix = a0;
}

float VIAtmosphere::Intensity() const
{
    return intensity;
}

float VIAtmosphere::ParticleScale() const
{
    return particleScale;
}

void VIAtmosphere::SetParticleScale(float a0)
{
    particleScale = a0;
}

int VIAtmosphere::SetPlaneOfSky(int a0)
{
    if (planes[1] == -1)
        return 0;
    planeOfSky = a0;
    plane = planes[a0];
    return 0;
}

float VIAtmosphere::LavastormIntensity() const
{
    if (fireDefinition == -1 || smokeDefinition == -1)
        return 0.0f;
    return lavastormIntensity;
}
