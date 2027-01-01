// VICamera: the line and the space behind a place on the screen.
#define VIMATRIX44_CTOR
#define VIVECT4_PROJECT
#include "vimath.h"
#include "viraster_class.h"
#include "vifrustum.h"
#include "vicamera.h"

VIVect4 operator*(const VIVect4 &v, const VIMatrix44 &m);

int VICamera::CalcPick(const VIRaster &raster, const VIVect2I &at, float distance, VIVect3 &from, VIVect3 &to) const
{
    int left, top, right, bottom;
    VIVect4 point;
    VIVect3 near;
    VIVect3 far;
    VIVect3 direction;
    VIMatrix44 toWorld;
    if (toWorld.Invert(worldToClip) < 0)
        return -1;
    if (raster.GetViewport(left, top, right, bottom) < 0)
        return -1;
    float halfWidth = (right - left) * 0.5f;
    float halfHeight = (bottom - top) * 0.5f;

    point[0] = (at[0] - halfWidth) / halfWidth;
    point[1] = (at[1] - halfHeight) / -halfHeight;
    point[2] = -1.0f;
    point[3] = 1.0f;
    point = point * toWorld;
    point *= 1.0f / point[3];
    near[0] = point[0];
    near[1] = point[1];
    near[2] = point[2];

    point[0] = (at[0] - halfWidth) / halfWidth;
    point[1] = (at[1] - halfHeight) / -halfHeight;
    point[2] = 1.0f;
    point[3] = 1.0f;
    point = point * toWorld;
    point *= 1.0f / point[3];
    far[0] = point[0];
    far[1] = point[1];
    far[2] = point[2];

    direction = far;
    direction -= near;
    direction.Normalize();
    from.Set(near[0], near[1], near[2]);
    to.Set(direction[0] * distance + near[0], direction[1] * distance + near[1], direction[2] * distance + near[2]);
    return 0;
}

// The space behind a rectangle on the screen, down to `distance`: its eight corners, from the screen back into the world, and its planes.
// The compiler forgets what it knows after 1000 of its instructions; in retail that is inside the last corner, between corner[1] and
// corner[2]. The mixture of subscripts and members below is what brings it there.
int VICamera::CalcPickFrustum(const VIRaster &raster, const VIRect &area, float distance, VIFrustum &frustum) const
{
    int left, top, right, bottom;
    VIVect4 corner;
    VIMatrix44 toWorld;
    if (toWorld.Invert(worldToClip) < 0)
        return -1;
    if (raster.GetViewport(left, top, right, bottom) < 0)
        return -1;
    float halfWidth = (right - left) * 0.5f;
    float halfHeight = (bottom - top) * 0.5f;
    corner[0] = location[0] + direction[0] * distance;
    corner[1] = location[1] + direction[1] * distance;
    corner[2] = location[2] + direction[2] * distance;
    corner[3] = 1.0f;
    corner = corner * worldToClip;
    corner *= 1.0f / corner[3];
    float depth = corner[2];
    corner[0] = (area.min.x - halfWidth) / halfWidth;
    corner[1] = (area.min[1] - halfHeight) / -halfHeight;
    corner[2] = -1.0f;
    corner[3] = 1.0f;
    corner = corner * toWorld;
    corner *= 1.0f / corner[3];
    frustum.vertex[0].x = corner[0];
    frustum.vertex[0][1] = corner[1];
    frustum.vertex[0].z = corner[2];

    corner[0] = (area.min.x - halfWidth) / halfWidth;
    corner[1] = (area.min[1] - halfHeight) / -halfHeight;
    corner[2] = depth;
    corner[3] = 1.0f;
    corner = corner * toWorld;
    corner *= 1.0f / corner[3];
    frustum.vertex[4].x = corner[0];
    frustum.vertex[4][1] = corner[1];
    frustum.vertex[4].z = corner[2];

    corner[0] = (area.max[0] - halfWidth) / halfWidth;
    corner[1] = (area.min[1] - halfHeight) / -halfHeight;
    corner[2] = -1.0f;
    corner[3] = 1.0f;
    corner = corner * toWorld;
    corner *= 1.0f / corner[3];
    frustum.vertex[1].x = corner[0];
    frustum.vertex[1][1] = corner[1];
    frustum.vertex[1].z = corner[2];

    corner[0] = (area.max[0] - halfWidth) / halfWidth;
    corner[1] = (area.min[1] - halfHeight) / -halfHeight;
    corner[2] = depth;
    corner[3] = 1.0f;
    corner = corner * toWorld;
    corner *= 1.0f / corner[3];
    frustum.vertex[5].x = corner[0];
    frustum.vertex[5][1] = corner[1];
    frustum.vertex[5].z = corner[2];

    corner[0] = (area.max[0] - halfWidth) / halfWidth;
    corner[1] = (area.max[1] - halfHeight) / -halfHeight;
    corner[2] = -1.0f;
    corner[3] = 1.0f;
    corner = corner * toWorld;
    corner *= 1.0f / corner[3];
    frustum.vertex[2].x = corner[0];
    frustum.vertex[2][1] = corner[1];
    frustum.vertex[2].z = corner[2];

    corner[0] = (area.max[0] - halfWidth) / halfWidth;
    corner[1] = (area.max[1] - halfHeight) / -halfHeight;
    corner[2] = depth;
    corner[3] = 1.0f;
    corner = corner * toWorld;
    corner *= 1.0f / corner[3];
    frustum.vertex[6].x = corner[0];
    frustum.vertex[6][1] = corner[1];
    frustum.vertex[6].z = corner[2];

    corner[0] = (area.min.x - halfWidth) / halfWidth;
    corner[1] = (area.max[1] - halfHeight) / -halfHeight;
    corner[2] = -1.0f;
    corner[3] = 1.0f;
    corner = corner * toWorld;
    corner *= 1.0f / corner[3];
    frustum.vertex[3].x = corner[0];
    frustum.vertex[3][1] = corner[1];
    frustum.vertex[3].z = corner[2];

    corner[0] = (area.min.x - halfWidth) / halfWidth;
    corner[1] = (area.max[1] - halfHeight) / -halfHeight;
    corner[2] = depth;
    corner[3] = 1.0f;
    corner = corner * toWorld;
    corner *= 1.0f / corner[3];
    frustum.vertex[7].x = corner[0];
    frustum.vertex[7][1] = corner[1];
    frustum.vertex[7].z = corner[2];
    frustum.CalcPlanes();
    return 0;
}
