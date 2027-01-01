// Snowblind particle system: the attributes a particle definition and its motifs share (srs/VIParticleAttributes).
#pragma implementation "viparticle.h"
#include "viparticle.h"

#ifndef FAYDARK_PC
void *operator new[](__SIZE_TYPE__ size) throw();
#endif
extern "C" void *memset(void *to, int value, __SIZE_TYPE__ size);
extern "C" char *strcpy(char *dst, const char *src);
extern "C" unsigned int VIHashResourceID(const char *name);

VIParticleAttributes::VIParticleAttributes()
{
    memset(this, 0, sizeof(VIParticleAttributes));
    SetFriction(0.0f);
    SetBirthrate(100.0f);
    SetBirthrateVar(0.0f);
    SetLifespan(0.5f);
    SetLifespanVar(0.0f);
    SetVelocity(2.0f);
    SetVelocityVar(0.0f);
    SetStartSize(0.2f);
    SetStartSizeVar(0.0f);
    SetEndSize(0.2f);
    SetEndSizeVar(0.0f);
    SetStartColorVar(VIColor32F(0.0f, 0.0f, 0.0f, 0.0f));
    SetEndColorVar(VIColor32F(0.0f, 0.0f, 0.0f, 0.0f));
    SetInheritVelocity(0.0f);
    SetDeltaSpawn(0.0f);
    SetNozzleAxis(VIVect3(0.0f, 1.0f, 0.0f));
    SetNozzleHprVar(VIVect3(1.0f, 1.0f, 1.0f));
    SetGradientRepeat(1.0f);
    SetGravityOn(0);
    for (int i = 0; i < 32; i++)
        SetGradientColor(i, VIColor32F(1.0f, 1.0f - i / 31.0f, 0.0f, 1.0f - i / 31.0f));
}

float VIParticleAttributes::Friction() const
{
    return friction;
}

void VIParticleAttributes::SetFriction(float v)
{
    friction = v;
    changed++;
}

float VIParticleAttributes::Birthrate() const
{
    return birthrate;
}

void VIParticleAttributes::SetBirthrate(float v)
{
    birthrate = v;
    changed++;
}

float VIParticleAttributes::BirthrateVar() const
{
    return birthrateVar;
}

void VIParticleAttributes::SetBirthrateVar(float v)
{
    birthrateVar = v;
    changed++;
}

float VIParticleAttributes::Lifespan() const
{
    return lifespan;
}

void VIParticleAttributes::SetLifespan(float v)
{
    lifespan = v;
    changed++;
}

float VIParticleAttributes::LifespanVar() const
{
    return lifespanVar;
}

void VIParticleAttributes::SetLifespanVar(float v)
{
    lifespanVar = v;
    changed++;
}

float VIParticleAttributes::Velocity() const
{
    return velocity;
}

void VIParticleAttributes::SetVelocity(float v)
{
    velocity = v;
    changed++;
}

float VIParticleAttributes::VelocityVar() const
{
    return velocityVar;
}

void VIParticleAttributes::SetVelocityVar(float v)
{
    velocityVar = v;
    changed++;
}

float VIParticleAttributes::StartSize() const
{
    return startSize;
}

void VIParticleAttributes::SetStartSize(float v)
{
    startSize = v;
    changed++;
}

float VIParticleAttributes::StartSizeVar() const
{
    return startSizeVar;
}

void VIParticleAttributes::SetStartSizeVar(float v)
{
    startSizeVar = v;
    changed++;
}

float VIParticleAttributes::EndSize() const
{
    return endSize;
}

void VIParticleAttributes::SetEndSize(float v)
{
    endSize = v;
    changed++;
}

float VIParticleAttributes::EndSizeVar() const
{
    return endSizeVar;
}

void VIParticleAttributes::SetEndSizeVar(float v)
{
    endSizeVar = v;
    changed++;
}

float VIParticleAttributes::InheritVelocity() const
{
    return inheritVelocity;
}

void VIParticleAttributes::SetInheritVelocity(float v)
{
    inheritVelocity = v;
    changed++;
}

float VIParticleAttributes::DeltaSpawn() const
{
    return deltaSpawn;
}

void VIParticleAttributes::SetDeltaSpawn(float v)
{
    deltaSpawn = v;
    changed++;
}

const VIColor32F &VIParticleAttributes::StartColorVar() const
{
    return startColorVar;
}

void VIParticleAttributes::SetStartColorVar(const VIColor32F &c)
{
    startColorVar = c;
    changed++;
}

const VIColor32F &VIParticleAttributes::EndColorVar() const
{
    return endColorVar;
}

void VIParticleAttributes::SetEndColorVar(const VIColor32F &c)
{
    endColorVar = c;
    changed++;
}

const VIColor32F &VIParticleAttributes::GradientColor(int i) const
{
    return gradient[i];
}

void VIParticleAttributes::SetGradientColor(int i, const VIColor32F &c)
{
    gradient[i] = c;
    changed++;
}

float VIParticleAttributes::GradientRepeat() const
{
    return gradientRepeat;
}

void VIParticleAttributes::SetGradientRepeat(float v)
{
    gradientRepeat = v;
    changed++;
}

const VIVect3 &VIParticleAttributes::InnerOffset() const
{
    return innerOffset;
}

void VIParticleAttributes::SetInnerOffset(const VIVect3 &v)
{
    if (v.x != 0.0f || v.y != 0.0f || v.z != 0.0f)
        innerOffsetSet = 1;
    else
        innerOffsetSet = 0;
    innerOffset = v;
    changed++;
}

const VIVect3 &VIParticleAttributes::InnerHprVar() const
{
    return innerHprVar;
}

void VIParticleAttributes::SetInnerHprVar(const VIVect3 &v)
{
    if (v.x != 0.0f || v.y != 0.0f || v.z != 0.0f)
        innerHprVarSet = 1;
    else
        innerHprVarSet = 0;
    innerHprVar = v;
    changed++;
}

const VIVect3 &VIParticleAttributes::OuterOffset() const
{
    return outerOffset;
}

void VIParticleAttributes::SetOuterOffset(const VIVect3 &v)
{
    if (v.x != 0.0f || v.y != 0.0f || v.z != 0.0f)
        outerOffsetSet = 1;
    else
        outerOffsetSet = 0;
    outerOffset = v;
    changed++;
}

const VIVect3 &VIParticleAttributes::OuterHprVar() const
{
    return outerHprVar;
}

void VIParticleAttributes::SetOuterHprVar(const VIVect3 &v)
{
    if (v.x != 0.0f || v.y != 0.0f || v.z != 0.0f)
        outerHprVarSet = 1;
    else
        outerHprVarSet = 0;
    outerHprVar = v;
    changed++;
}

const VIVect3 &VIParticleAttributes::NozzleAxis() const
{
    return nozzleAxis;
}

void VIParticleAttributes::SetNozzleAxis(const VIVect3 &v)
{
    nozzleAxis = v;
    nozzleAxis.Normalize();
    changed++;
}

const VIVect3 &VIParticleAttributes::NozzleHprVar() const
{
    return nozzleHprVar;
}

void VIParticleAttributes::SetNozzleHprVar(const VIVect3 &v)
{
    if (v.x != 0.0f || v.y != 0.0f || v.z != 0.0f)
        nozzleHprVarSet = 1;
    else
        nozzleHprVarSet = 0;
    nozzleHprVar = v;
    changed++;
}

int VIParticleAttributes::GravityOn() const
{
    return gravity < 0.0f;
}

void VIParticleAttributes::SetGravityOn(int on)
{
    if (on)
        gravity = -5.0f;
    else
        gravity = 0.0f;
    changed++;
}

int VIParticleAttributes::IsPatternSet() const
{
    return pattern != 0;
}

int VIParticleAttributes::PatternSize() const
{
    return patternSize;
}

const VIVect3 &VIParticleAttributes::Pattern(int i) const
{
    return pattern[i];
}

int VIParticleAttributes::SetPattern(VIVect3 *points, int count)
{
    if (!points || count <= 0)
        return -1;
    ClearPattern();
    pattern = new VIVect3[count];
    if (!pattern)
        return -1;
    patternSize = count;
    for (int i = 0; i < count; i++)
        pattern[i] = points[i];
    changed++;
    return 0;
}

void VIParticleAttributes::ClearPattern()
{
    if (pattern)
        delete[] pattern;
    pattern = 0;
    patternSize = 0;
    changed++;
}

VIParticleMotif::VIParticleMotif()
{
    SetName("");
}

VIParticleMotif::~VIParticleMotif()
{
}

const char *VIParticleMotif::Name() const
{
    return name;
}

void VIParticleMotif::SetName(const char *s)
{
    strcpy(name, s);
    nameHash = VIHashResourceID(s);
}

unsigned int VIParticleMotif::NameHash() const
{
    return nameHash;
}

VIParticleDefinitionEx::VIParticleDefinitionEx()
{
    blendMode = BLEND_0;
    zWrite = 0;
    zTest = 1;
    textureConfiguration = TEXTURES1;
}

VIParticleDefinitionEx::BLENDMODE VIParticleDefinitionEx::BlendMode() const
{
    return blendMode;
}

void VIParticleDefinitionEx::SetBlendModeEx(BLENDMODE v)
{
    blendMode = v;
}

int VIParticleDefinitionEx::ZWrite() const
{
    return zWrite;
}

void VIParticleDefinitionEx::SetZWriteEx(bool v)
{
    zWrite = v;
}

int VIParticleDefinitionEx::ZTest() const
{
    return zTest;
}

void VIParticleDefinitionEx::SetZTestEx(bool v)
{
    zTest = v;
}

int VIParticleDefinitionEx::TextureConfiguration() const
{
    return textureConfiguration;
}

void VIParticleDefinitionEx::SetTextureConfigurationEx(int v)
{
    textureConfiguration = (TEXTURES)v;
}

VIParticleMotif *VIParticleDefinitionEx::FindMotif(const char *s) const
{
    return FindMotif(VIHashResourceID(s));
}

VIParticleMotif *VIParticleDefinitionEx::FirstMotif() const
{
    if (motifs.Size())
        return motifs[motifs.Begin()];
    return 0;
}

int VIParticleDefinitionEx::MotifCount() const
{
    return motifs.Size();
}
