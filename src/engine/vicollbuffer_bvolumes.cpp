// VICollBuffer: the bounding boxes of the strips, the groups and the whole buffer.
#include "vimath.h"
#include "vipackedvect.h"
#include "vicollide.h"

int VICollBuffer::CalcBVolumes(int numGroups, VIVect3 *groups)
{
    VIBBox faceBox, stripBox;
    int f, strip, left, vertex;
    int firstFace = 1;
    strip = 0;
    vertex = 0;

    for (f = 0; f < numFaces; f++) {
        int first = 1;
        left = faces[f].strips;
        while (left) {
            int count = strips[strip].count;
            int firstInStrip = 1;
            while (count) {
                switch (type) {
                case COLLBUFFER_V: {
                    VIVect3 *at = &((VIVect3 *)vertices)[vertex];
                    faceBox.Bound(first, *at);
                    stripBox.Bound(firstInStrip, *at);
                    first = 0;
                    firstInStrip = 0;
                    break;
                }
                case COLLBUFFER_PACKV: {
                    VIVect3S16 *from = &((VIVect3S16 *)vertices)[vertex];
                    VIVect3 at;
                    at.Set(from->x * scale, from->y * scale, from->z * scale);
                    faceBox.Bound(first, at);
                    stripBox.Bound(firstInStrip, at);
                    first = 0;
                    firstInStrip = 0;
                    break;
                }
                case COLLBUFFER_PACKVGF: {
                    VertexPackVGF *from = &((VertexPackVGF *)vertices)[vertex];
                    VIVect3 at;
                    at.Set(from->at.x * scale, from->at.y * scale, from->at.z * scale);
                    at += groups[from->group];
                    faceBox.Bound(first, at);
                    stripBox.Bound(firstInStrip, at);
                    first = 0;
                    firstInStrip = 0;
                    break;
                }
                default:
                    return -1;
                }
                count--;
                vertex++;
            }
            strips[strip].box = stripBox;
            left--;
            strip++;
        }
        faces[f].box = faceBox;
        if (firstFace) {
            box = faceBox;
            firstFace = 0;
        } else {
            box.Union(box, faceBox);
        }
    }
    return 0;
}
