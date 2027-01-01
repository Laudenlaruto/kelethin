// Creature::getNextRoutePoint (main/Creature). In creature.cpp it compiles 53/54 (the first branch's delay slot gets
// filled): its code depends on how much the compiler read before it, so it has its own file.
#include "creature.h"

int Creature::getNextRoutePoint(Point3 *out, Point3 target, float closeRadius, float shootRadius, int mode)
{
    if (!out)
        return 0;
    int found = 0;
    out->x = -1.0f;
    out->y = -1.0f;
    int idx = routeIndex;
    if (idx < 16) {
        if (route[idx].x == -1) {
            plotRoute(target, closeRadius, shootRadius, mode);
        } else {
            routeIndex = idx + 1;
            if (routeIndex == 16) {
                plotRoute(target, closeRadius, shootRadius, mode);
            } else if (route[routeIndex].x == -1) {
                plotRoute(target, closeRadius, shootRadius, mode);
            } else {
                found = 1;
                out->x = route[routeIndex].x;
                out->y = route[routeIndex].y;
            }
        }
    }
    return found;
}
