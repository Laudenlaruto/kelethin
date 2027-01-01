// Small accessors of srs/VIScene.
#include "viscene.h"

long VIScene::GetTime()
{
    return time;
}

void VIScene::ClearShadowQueue()
{
    numShadowed = 0;
}

int VIScene::GetNullSprite()
{
    return nullSprite;
}

int VIScene::GetLightUISprite()
{
    return lightUISprite;
}

int VIScene::GetSoundUISprite()
{
    return soundUISprite;
}

int VIScene::GetParticleUISprite()
{
    return particleUISprite;
}

int VIScene::GetPointUISprite()
{
    return pointUISprite;
}

int VIScene::GetStreamAudioUISprite()
{
    return streamAudioUISprite;
}

int VIScene::GetRadialFloraMode() const
{
    return floraMode;
}

int VIScene::GetWorldGridNumRows()
{
    return world.rows;
}

int VIScene::GetWorldGridNumCols()
{
    return world.columns;
}

float VIScene::GetWorldGridSize()
{
    return world.size;
}

const VIBBox &VIScene::GetWorldBBox()
{
    return world.bounds;
}

int VIScene::GetActorBBoxDrawStyle() const
{
    return bboxDrawStyle;
}

int VIScene::SetTime(long newTime)
{
    time = newTime;
    return 0;
}

VISprite *VIScene::Sprite(int i)
{
    return sprites[i];
}

int VIScene::SetLightUISprite(int sprite)
{
    lightUISprite = sprite;
    return 0;
}

int VIScene::SetSoundUISprite(int sprite)
{
    soundUISprite = sprite;
    return 0;
}

int VIScene::SetParticleUISprite(int sprite)
{
    particleUISprite = sprite;
    return 0;
}

int VIScene::SetPointUISprite(int sprite)
{
    pointUISprite = sprite;
    return 0;
}

int VIScene::SetStreamAudioUISprite(int sprite)
{
    streamAudioUISprite = sprite;
    return 0;
}

VIHSpriteAnim *VIScene::Animation(int i)
{
    return animations[i];
}

VIRefMap *VIScene::RefMap(int i)
{
    return refMaps[i];
}

VIStaticLighting *VIScene::StaticLighting(int i)
{
    return staticLightings[i];
}

int VIScene::SetPersonalLightMode(VIPersonalLightMode mode)
{
    personalLightMode = mode;
    return 0;
}

int VIScene::SetRadialFloraMode(VIRadialFloraMode mode)
{
    floraMode = mode;
    return 0;
}

int VIScene::GetTerrainGridNumRows() const
{
    return world.cells * world.rows;
}

int VIScene::GetTerrainGridNumCols() const
{
    return world.cells * world.columns;
}

float VIScene::GetTerrainGridSize() const
{
    return world.size / world.cells;
}

int VIScene::GetTerrainProfile(int row, int col) const
{
    return world.GetTerrainProfile(row, col);
}

int VIScene::GetTerrainProfile(const VIVect3 &pos) const
{
    return world.CalcTerrainProfile(pos);
}

int VIScene::GetTerrainGridCell(const VIVect3 &pos, int &row, int &col) const
{
    return world.CalcTerrainCell(pos, row, col);
}

int VIScene::GetTerrainGridCellBVolume(int row, int col, VIBBox &box) const
{
    return world.CalcTerrainCellBVolume(row, col, box);
}

int VIScene::GetNumActors() const
{
    return actors.Size();
}

int VIScene::IsActorProxy(ptrint actor)
{
    return (((VIActor *)actor)->flags >> 2) & 1;
}

int VIScene::IsActorStatic(ptrint actor)
{
    return (((VIActor *)actor)->flags >> 3) & 1;
}

const VIVect3 &VIScene::GetActorLocation(ptrint actor) const
{
    return ((VIActor *)actor)->location;
}

const VIVect3 &VIScene::GetActorHPR(ptrint actor) const
{
    return ((VIActor *)actor)->rotation;
}

float VIScene::GetActorScale(ptrint actor) const
{
    return ((VIActor *)actor)->scale;
}

int VIScene::GetActorSprite(ptrint actor) const
{
    return ((VIActor *)actor)->sprite;
}

VISprite *VIScene::GetActorSpritePtr(ptrint actor) const
{
    return sprites[((VIActor *)actor)->sprite];
}

int VIScene::SetActorVisibility(ptrint actor, int on)
{
    if (on)
        ((VIActor *)actor)->flags &= ~0x1;
    else
        ((VIActor *)actor)->flags |= 0x1;
    return 0;
}

int VIScene::SetActorBBoxVisibility(ptrint actor, int on)
{
    if (on)
        ((VIActor *)actor)->flags |= 0x2;
    else
        ((VIActor *)actor)->flags &= ~0x2;
    return 0;
}

int VIScene::SetActorCollideable(ptrint actor, int on)
{
    if (on)
        ((VIActor *)actor)->flags &= ~0x10;
    else
        ((VIActor *)actor)->flags |= 0x10;
    return 0;
}

int VIScene::SetActorAudible(ptrint actor, int on)
{
    if (on)
        ((VIActor *)actor)->flags &= ~0x20;
    else
        ((VIActor *)actor)->flags |= 0x20;
    return 0;
}

int VIScene::IsActorVisible(ptrint actor)
{
    return (((VIActor *)actor)->flags ^ 1) & 1;
}

int VIScene::IsActorBBoxVisible(ptrint actor)
{
    return (((VIActor *)actor)->flags >> 1) & 1;
}

int VIScene::IsActorCollideable(ptrint actor)
{
    return !((((VIActor *)actor)->flags >> 4) & 1);
}

int VIScene::IsActorAudible(ptrint actor)
{
    return !((((VIActor *)actor)->flags >> 5) & 1);
}

int VIScene::SetActorID(ptrint actor, int id)
{
    ((VIActor *)actor)->id = id;
    return 0;
}

int VIScene::GetActorID(ptrint actor)
{
    return ((VIActor *)actor)->id;
}

int VIScene::SetActorBBoxDrawStyle(VISceneBBoxDrawStyle style)
{
    bboxDrawStyle = style;
    return 0;
}
