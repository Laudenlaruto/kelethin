// The k-d tree that collisions are looked up in (unit main/kdtreeGo).
#ifndef KDTREE_H
#define KDTREE_H

struct PolysetHeader;

// A bounding box: low and high bound for each axis.
struct mgkdbbox {
    union Axis {
        struct {
            int lo, hi;
        };
        int v[2];
    } axis[3];
};

int megatileKDTreeGenerate(PolysetHeader *polysets, int n, short *tree, int *nTree, short *work, int max, mgkdbbox *boxes, char *marks);

#endif
