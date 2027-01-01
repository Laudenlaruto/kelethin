// Light's constructor from a position, a colour, a radius and a sort key: how the game builds nearly every light, always in
// the initialiser list of the object that owns it. Include it after Light is defined.
#ifndef LIGHTSET_H
#define LIGHTSET_H

void lightAdd(Light *l);

// The falloff is 1 / radius^2; characters and world get the same light. It registers itself.
inline Light::Light(Point3 at, short r, short g, short b, short a, float radius, float sortKey)
{
    castsFloorLight = 0;
    *(Point3 *)&x = at;
    this->radius = radius;
    worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    intensity = falloff;
    worldDirZ = falloff;
    worldDirW = sortKey;
    colR = r;
    colG = g;
    colB = b;
    colA = a;
    worldCol[0] = r;
    worldCol[1] = g;
    worldCol[2] = b;
    worldCol[3] = a;
    mode = 0;
    lightAdd(this);
}

// The same for a light that exists already, leaving castsFloorLight as it is.
inline void lightSetValues(Light *l, Point3 at, short r, short g, short b, short a, float radius, float sortKey)
{
    *(Point3 *)&l->x = at;
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
    l->worldDirW = sortKey;
    l->colR = r;
    l->colG = g;
    l->colB = b;
    l->colA = a;
    l->worldCol[0] = r;
    l->worldCol[1] = g;
    l->worldCol[2] = b;
    l->worldCol[3] = a;
    l->mode = 0;
    lightAdd(l);
}

// lightSetValues for a light that casts no floor light.
inline void lightSet(Light *l, Point3 at, short r, short g, short b, short a, float radius, float sortKey)
{
    l->castsFloorLight = 0;
    lightSetValues(l, at, r, g, b, a, radius, sortKey);
}

#endif
