// srs/VIVect4: conversion from the double vector.
#include "vimath.h"

VIVect4 &VIVect4::operator=(const VIVect4D &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
    w = v.w;
    return *this;
}
