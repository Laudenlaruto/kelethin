// srs/VIWalkCamera: initialisation from a camera.
#include "vicamera.h"
#include "viwalkcamera.h"

int VIWalkCamera::Init(VICamera &camera, VIScene &scene)
{
    VIVect3 angles;
    camera.direction.HPR(&angles.x, &angles.y, &angles.z);
    return Init(camera.location, angles, camera, scene);
}
