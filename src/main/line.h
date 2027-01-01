// The "game lines" (unit main/Line): polylines placed in the level editor, which things walk along or collide with.
#ifndef LINE_H
#define LINE_H

#include "point.h"
#include "new.h"

struct LinePoint {
    Point3 pos;
    Point3 dir;                         // 0x0C: the plane the point is crossed on
    Point3 normal;                      // 0x18: faces the side the line is walked on
    Point3 bisect;                      // 0x24: normal shared with the previous segment
    float seg;                          // 0x30: length of the segment starting here
    float cum;                          // 0x34: length of the line before this point
    float bend;                         // 0x38: 1 - cos of the angle to the previous segment
    int index;                          // 0x3C: the position of the point in the line
};

struct Line {
    Line(Point3 at, short heading, char **tags);
    Line(Line *a, Line *b, int skip);
    void initializeMe();
    ~Line();
    void operator delete(void *p) { blockFree(p); }
    char *name;                         // 0x00
    int count;                          // 0x04: number of points
    int closed;                         // 0x08
    int flags;                          // 0x0C: bit 0 is set for lines that can be collided with
    float length;                       // 0x10: total length
    LinePoint *points;                  // 0x14
};

// Where a ray crosses a line.
struct gameLineCollisionPacket {
    Line *line;                         // 0x00
    LinePoint *point;                   // 0x04: the point the segment starts at
    Point3 pos;                         // 0x08
    int pad14;
};

int gameLineRayCollision(Point3 *a, Point3 *b, gameLineCollisionPacket *out, int max);

#endif
