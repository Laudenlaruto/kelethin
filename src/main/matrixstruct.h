// The matrices that classes hold. The functions are in math3d.h.
#ifndef MATRIXSTRUCT_H
#define MATRIXSTRUCT_H

struct Matrix33 {               // a rotation, row by row
    float m[9];
};

struct Matrix34 {               // a rotation, row by row, then the place
    float m[12];
};

#endif
