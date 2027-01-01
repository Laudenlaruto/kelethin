// Rigid-body physics (main/quaternionToMatrix).
#ifndef BODY_H
#define BODY_H

#include "item.h"
#include "vec.h"
#include "math3d.h"
#include "bodystruct.h"

struct F2 {
    float v[2];
};
struct F4 {
    float v[4];
};

extern const F2 D_00483E78[];
extern const F4 D_00463168;

void quaternionToMatrix(float *m, Quat *q);
void quaternionToMatrixT(Matrix33 *m, Quat *q);

void bodyInit(_body *b, float mass, float k, float sx, float sy, float sz);
void quatNormalize(Quat *q);
Quat *quatMul(Quat *out, Quat *a, Quat *b);
void makeQuaternion(Quat *q, short angle, float x, float y, float z);
void bodyApplyForce(_body *b, Point3 force, Point3 torque, float dt);
void bodyUpdateMatrix(_body *b);
void bodyGetVelocity(_body *b, Point3 *p, Point3 *out);
void bodyApplyImpulse(_body *b, Point3 p, Point3 n, float e);
float computeDelAccel(_body *b, Point3 *p, Point3 n);
void bodyAddForce(_body *b, Point3 *p, Point3 *f, Point3 *forceSum, Point3 *torqueSum);
void bodyGetAcceleration(_body *b, Point3 *p, Point3 *lin, Point3 *ang, Point3 *out);
void findContactForces(int n, float *a, float *b, float *out);
void testFCF();

#endif
