// 3D math types and helpers (unit main/evalHermite3D).
#ifndef MATH3D_H
#define MATH3D_H

#include "item.h"
#include "matrixstruct.h"

struct Matrix44 {
    float m[16];
};

// A 3x3 rotation stored as three columns of four floats (the fourth unused), for the VU.
struct VUMatrix34 {
    float m[12];
};

float evalHermite(float t, float p0, float p1, float m0, float m1);
Matrix33 *matMul(Matrix33 *out, Matrix33 *a, Matrix33 *b);
Matrix44 *matMul(Matrix44 *out, Matrix44 *a, Matrix44 *b);
Matrix34 *matMul(Matrix34 *out, Matrix34 *a, Matrix34 *b);
Matrix34 *matMul(Matrix34 *out, Matrix33 *a, Matrix34 *b);
Matrix44 *matMul(Matrix44 *out, Matrix34 *a, Matrix44 *b);
void matTrans(Matrix34 *a, float x, float y, float z);
void matTrans(Matrix44 *a, float x, float y, float z);
void matIdent(Matrix33 *m);
Matrix33 *matTranspose(Matrix33 *out, Matrix33 *m);
void matInvert(Matrix44 *out, Matrix44 *in);
void matInvert(Matrix34 *out, Matrix34 *in);
float distanceToPlane(Point3 *a, Point3 *b, Point3 *c);
Point3 *matUntransform(Point3 *out, Matrix33 *m, Point3 *in);
Point3 *matTransform(Point3 *out, Matrix33 *m, Point3 *in);
Point3 *matTransform(Point3 *out, Matrix34 *m, Point3 *in);
float matTransform(Point3 *out, Matrix44 *m, Point3 *in);
float matUntransform(Point3 *out, Matrix44 *m, Point3 *in);
Point3 *matTransform34Vec(Point3 *out, Matrix34 *m, Point3 *in);
Point3 *matUntransform34Vec(Point3 *out, Matrix34 *m, Point3 *in);
void matConvertToGL(float *out, Matrix33 *m, Point3 *p);

#endif
