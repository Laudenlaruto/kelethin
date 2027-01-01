// The start-up code of the unit that begins with route_generation: the tables of the route search.
#include "vec.h"

int route_generation = 0;

#include "route.h"
RouteLink routeLinks[16];

RouteHeap heap[512];

Point3 route_dirs[8];
