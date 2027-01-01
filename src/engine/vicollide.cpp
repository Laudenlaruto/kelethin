// Small accessors of srs/VICollide.

#include "vimath.h"
#include "vicollide.h"

extern "C" void sceVu0CopyMatrix(void *, const void *);

extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);

const VIMatrix44 &VICollide::GetWorld() const
{
    return matrix;
}

int VICollide::Close()
{
    return Clear() < 0 ? -1 : 0;
}

VICollBuffer *VICollide::CollBuffer(int a0)
{
    return buffers[a0];
}

int VICollide::ShareCollBuffer(int a0)
{
    buffers[a0]->users++;
    return 0;
}

int VICollide::Init()
{
    matrix.Identity();
    inverse.Identity();
    return 0;
}

int VICollide::SetPreTranslations(int a0, VIVect3 *a1)
{
    memcpy(&groups[0], a1, a0 * sizeof(VIVect3));
    return 0;
}

int VICollide::Reset()
{
    if (Clear() < 0)
        return -1;
    matrix.Identity();
    inverse.Identity();
    return 0;
}

int VICollide::SetWorld(const VIMatrix44 &a0)
{
    sceVu0CopyMatrix(&matrix, &a0);
    inverse.InvertAffine(matrix);
    return 0;
}
