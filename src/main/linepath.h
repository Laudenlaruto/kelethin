// The state of something that follows a path line (see line.cpp).
#ifndef LINEPATH_H
#define LINEPATH_H

struct LinePoint;

struct gameLinePathState {
    Point3 *start;                      // 0x00
    Point3 dir;                         // 0x04: heading of the segment it is on (x, y used)
    char moved;                         // 0x10
    char placed;                        // 0x11: initPosition has been run
    char pad12[2];
    char *path;                         // 0x14
    char pad18[4];
    int line;                           // 0x1C: index of the line
    int index;                          // 0x20: the point it has got to
    int laps;                           // 0x24
    short yaw;                          // 0x28
    char pad2A[2];
    float progress;                     // 0x2C: how far along the whole line, 0..1
    LinePoint *cur;                     // 0x30
    LinePoint *next;                    // 0x34
};
void gameLineInitPathState(gameLinePathState *s, char *path, Point3 *start);
int gameLineUpdatePosition(gameLinePathState *s);

#endif
