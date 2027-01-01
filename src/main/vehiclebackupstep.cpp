// Vehicle::backup (unit main/Vehicle), on its own.
#include "vehicle.h"

static inline void scale(Point3 *out, Point3 *v, float k)
{
    out->x = v->x * k;
    out->y = v->y * k;
    out->z = v->z * k;
}

static inline void sub(Point3 *a, Point3 *b)
{
    a->x -= b->x;
    a->y -= b->y;
    a->z -= b->z;
}

// Steps the body back by one frame of its velocity and turns it back by one frame of its spin.
void Vehicle::backup()
{
    Point3 d;
    Point3 t;
    Point3 w;
    Quat h;
    Quat o;
    backupJustForces();
    scale(&t, &vel, 39.0f);
    scale(&d, &t, 0.016666666f);
    sub(&pos, &d);
    scale(&w, &spin, -0.016666666f);
    h.x = w.x * 0.5f;
    h.y = w.y * 0.5f;
    h.z = w.z * 0.5f;
    h.w = 0.0f;
    quatMul(&o, &quat, &h);
    quat.x += o.x;
    quat.y += o.y;
    quat.z += o.z;
    quat.w += o.w;
    quatNormalize(&quat);
    quatToMat(&orient, &quat);
}
