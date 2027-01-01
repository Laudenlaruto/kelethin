// Point3 and Point2: a place or a direction in the world, and on the ground. The arithmetic is in vec.h.
#ifndef POINT_H
#define POINT_H

struct Point3 {
    float x, y, z;
    Point3() {}
    Point3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
#ifdef POINT3_MEMBER_OPERATORS          // spellwizardbeamrun.cpp; the functions of vec.h everywhere else
    Point3 operator-(const Point3 &b) const { return Point3(x - b.x, y - b.y, z - b.z); }
    Point3 operator+(const Point3 &b) const { return Point3(x + b.x, y + b.y, z + b.z); }
    Point3 operator*(float s) const { return Point3(x * s, y * s, z * s); }
#endif
};

struct Point2 {
    float x, y;
    Point2() {}
    Point2(float ax, float ay) { x = ax; y = ay; }
#if defined(POINT2_DTOR) && !defined(FAYDARK_PC)     // for the files that pass it by value: with a destructor it goes by reference, as in retail
    ~Point2() {}
#elif defined(POINT2_COPY) && !defined(FAYDARK_PC)   // isolated.cpp (shootGoal, noShootGoal): so does one with a copy constructor; the destructor changes how they return
    Point2(const Point2 &o) { x = o.x; y = o.y; }
#endif
};

#endif
