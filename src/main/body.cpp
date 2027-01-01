// Rigid-body physics (main/quaternionToMatrix).
#include "body.h"
#include "net.h"

// Rotation matrix of a quaternion (transposed layout, scaled by 2 / |q|^2), products in the textbook order.
void quaternionToMatrixT(Matrix33 *m, Quat *q)
{
    float x = q->x;
    float y = q->y;
    float z = q->z;
    float w = q->w;
    float s = 2.0f / (x * x + y * y + z * z + w * w);
    float xs = x * s;
    float ys = y * s;
    float zs = z * s;
    float wx = w * xs;
    float wy = w * ys;
    float wz = w * zs;
    float xx = x * xs;
    float xy = x * ys;
    float xz = x * zs;
    float yy = y * ys;
    float yz = y * zs;
    float zz = z * zs;
    m->m[0] = 1.0f - (yy + zz);
    m->m[3] = xy + wz;
    m->m[6] = xz - wy;
    m->m[1] = xy - wz;
    m->m[4] = 1.0f - (xx + zz);
    m->m[7] = yz + wx;
    m->m[2] = xz + wy;
    m->m[5] = yz - wx;
    m->m[8] = 1.0f - (xx + yy);
}

// The constant entries of the 4x4 matrix are stored last; written first they change the float numbering.
void quaternionToMatrix(float *m, Quat *q)
{
    float x = q->x;
    float y = q->y;
    float z = q->z;
    float w = q->w;
    float n = x * x + y * y + z * z + w * w;
    float s = 2.0f / n;
    float xs = x * s;
    float ys = y * s;
    float zs = z * s;
    float wx = w * xs;
    float wy = w * ys;
    float wz = w * zs;
    float xx = x * xs;
    float xy = x * ys;
    float xz = x * zs;
    float yy = y * ys;
    float yz = y * zs;
    float zz = z * zs;
    m[0] = 1.0f - (yy + zz);
    m[4] = xy + wz;
    m[8] = xz - wy;
    m[1] = xy - wz;
    m[5] = 1.0f - (xx + zz);
    m[9] = yz + wx;
    m[2] = xz + wy;
    m[6] = yz - wx;
    m[10] = 1.0f - (xx + yy);
    m[15] = 1.0f;
    m[13] = 0;
    m[14] = 0;
    m[3] = 0;
    m[7] = 0;
    m[11] = 0;
    m[12] = 0;
}

// Brings what follows from the turn and the angular momentum up to date: the matrices and the angular speed.
static inline void updateMatrices(_body *b)
{
    quatNormalize(&b->quat);
    quaternionToMatrixT(&b->orient, &b->quat);
    Matrix33 m, t;
    m.m[0] = b->orient.m[0] * b->invInertia[0];
    m.m[3] = b->orient.m[3] * b->invInertia[0];
    m.m[6] = b->orient.m[6] * b->invInertia[0];
    m.m[1] = b->orient.m[1] * b->invInertia[1];
    m.m[4] = b->orient.m[4] * b->invInertia[1];
    m.m[7] = b->orient.m[7] * b->invInertia[1];
    m.m[2] = b->orient.m[2] * b->invInertia[2];
    m.m[5] = b->orient.m[5] * b->invInertia[2];
    m.m[8] = b->orient.m[8] * b->invInertia[2];
    Matrix33 *rot = &b->rot;
    matTranspose(&t, &b->orient);
    matMul(rot, &m, &t);
    matUntransform(&b->angVel, rot, &b->angMom);
}

void bodyUpdateMatrix(_body *b)
{
    updateMatrices(b);
}

static inline void cross(Point3 *dst, const Point3 &a, const Point3 &b)
{
    Point3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    *dst = r;
}

// The velocity of the point `p` of the body: linear velocity plus angular velocity crossed with the offset from the
// center of mass.
void bodyGetVelocity(_body *b, Point3 *p, Point3 *out)
{
    Point3 d;
    d = *p - b->pos;
    cross(out, b->angVel, d);
    *out += b->vel * b->invMass;
}

void bodyGetAcceleration(_body *b, Point3 *p, Point3 *lin, Point3 *ang, Point3 *out)
{
    Point3 r;
    Point3 t;
    Point3 l;
    Point3 c;
    Point3 *pl = &l;
    matUntransform(pl, &b->rot, ang);
    Point3 *pb = &b->pos;
    float rx = p->x - pb->x;
    float ry = p->y - pb->y;
    float rz = p->z - pb->z;
    r.x = rx;
    r.y = ry;
    r.z = rz;
    c.x = l.y * r.z - l.z * r.y;
    c.y = l.z * r.x - pl->x * r.z;
    Point3 *pt = &t;
    c.z = pl->x * r.y - l.y * r.x;
    *out = c;
    pt->x = lin->x * b->invMass;
    t.y = lin->y * b->invMass;
    t.z = lin->z * b->invMass;
    float ox = out->x + pt->x;
    float oy = out->y + t.y;
    float oz = out->z + t.z;
    out->y = oy;
    out->x = ox;
    out->z = oz;
}

static inline void sub(Point3 *dst, const Point3 &a, const Point3 &b)
{
    dst->x = a.x - b.x;
    dst->y = a.y - b.y;
    dst->z = a.z - b.z;
}

void bodyApplyImpulse(_body *b, Point3 p, Point3 n, float e)
{
    Point3 r;
    Point3 v;
    Point3 rn;
    Point3 l;
    Point3 dv;

    bodyGetVelocity(b, &p, &v);
    float vn = dot(v, n);
    float j = vn * e - vn;
    if (j <= 0.0f)
        return;
    float invMass = b->invMass;
    sub(&r, p, b->pos);
    cross(&rn, r, n);
    matUntransform(&l, &b->rot, &rn);
    cross(&dv, l, r);
    float k = j / (invMass + dot(dv, n));
    Point3 imp = n * k;
    b->vel += imp;
    Point3 spin;
    cross(&spin, r, imp);
    b->angMom += spin;
    matUntransform(&b->angVel, &b->rot, &b->angMom);
}

// Box inertia: invInertia[i] = 12 / (mass * k * (sum of the other two squared sides)); w starts random.
void bodyInit(_body *b, float mass, float k, float sx, float sy, float sz)
{
    memset(b, 0, 0x98);
    Quat *q = &b->quat;
    b->quat.z = 1.0f;
    b->invMass = 1.0f / mass;
    b->invInertia[0] = 12.0f / (k * mass * (sy * sy + sz * sz));
    b->invInertia[1] = 12.0f / (k * mass * (sx * sx + sz * sz));
    b->invInertia[2] = 12.0f / (k * mass * (sx * sx + sy * sy));
    eRandState = eRandState * 1664525 + 1013904223;
    b->quat.w = (int)(eRandState >> 16) * (1.0f / 65536.0f);
    quatNormalize(q);
    b->angMom.x = 0;
    b->angMom.y = 0;
    b->angMom.z = 0;
    quatNormalize(q);
    Matrix33 *o = &b->orient;
    float x = q->x;
    float y = q->y;
    float z = q->z;
    float w = q->w;
    float s = 2.0f / (x * x + y * y + z * z + w * w);
    float xs = x * s;
    float ys = y * s;
    float zs = z * s;
    float wx = w * xs;
    float wy = w * ys;
    float wz = w * zs;
    float xx = x * xs;
    float xy = x * ys;
    float xz = x * zs;
    float yy = y * ys;
    float yz = y * zs;
    float zz = z * zs;
    o->m[0] = 1.0f - (yy + zz);
    o->m[3] = xy + wz;
    o->m[6] = xz - wy;
    o->m[1] = xy - wz;
    o->m[4] = 1.0f - (xx + zz);
    o->m[7] = yz + wx;
    o->m[2] = xz + wy;
    o->m[5] = yz - wx;
    o->m[8] = 1.0f - (xx + yy);
    matUntransform(&b->angVel, &b->rot, &b->angMom);
}

// Lets a force and a torque work on the body for `dt`.
void bodyApplyForce(_body *b, Point3 force, Point3 torque, float dt)
{
    Quat spin;
    spin.x = b->angVel.x;
    spin.y = b->angVel.y;
    spin.z = b->angVel.z;
    spin.w = 0.0f;
    Quat turn;
    quatMul(&turn, &spin, &b->quat);
    float half = dt * 0.5f;
    b->quat.w += turn.w * half;
    b->quat.x += turn.x * half;
    b->quat.y += turn.y * half;
    b->quat.z += turn.z * half;
    force *= dt;
    b->vel += force;
    torque *= dt;
    b->angMom += torque;
    updateMatrices(b);
}

float computeDelAccel(_body *b, Point3 *p, Point3 n)
{
    Point3 r;
    Point3 c1;
    Point3 l;
    Point3 c2;
    Point3 t1;
    Point3 t2;
    Point3 *pr = &r;
    float invMass = b->invMass;
    Point3 *pb = &b->pos;
    float ry = p->y - pb->y;
    float rx = p->x - pb->x;
    float rz = p->z - pb->z;
    pr->x = rx;
    r.z = rz;
    r.y = ry;
    t1.x = r.y * n.z - r.z * n.y;
    t1.y = r.z * n.x - pr->x * n.z;
    t1.z = pr->x * n.y - r.y * n.x;
    c1 = t1;
    Point3 *pl = &l;
    matUntransform(pl, &b->rot, &c1);
    t2.x = l.y * r.z - l.z * r.y;
    t2.y = l.z * pr->x - pl->x * r.z;
    t2.z = pl->x * r.y - l.y * pr->x;
    Point3 *pc = &c2;
    *pc = t2;
    return 1.0f / (invMass + (pc->x * n.x + c2.y * n.y + c2.z * n.z));
}

void bodyAddForce(_body *b, Point3 *p, Point3 *f, Point3 *forceSum, Point3 *torqueSum)
{
    Point3 r;
    Point3 t;
    Point3 c;
    Point3 *pb = &b->pos;
    forceSum->x += f->x;
    forceSum->y += f->y;
    forceSum->z += f->z;
    r.x = p->x - pb->x;
    r.y = p->y - pb->y;
    r.z = p->z - pb->z;
    c.x = r.y * f->z - r.z * f->y;
    c.y = r.z * f->x - r.x * f->z;
    c.z = r.x * f->y - r.y * f->x;
    Point3 *pt = &t;
    *pt = c;
    torqueSum->x += pt->x;
    torqueSum->y += t.y;
    torqueSum->z += t.z;
}

void testFCF()
{
    float a[2] = {-1.0f, -1.0f};
    float b[4] = {1.0f, 1.0f, 0.1f, 1.0f};
    float c[4];
    findContactForces(2, a, b, c);
}
