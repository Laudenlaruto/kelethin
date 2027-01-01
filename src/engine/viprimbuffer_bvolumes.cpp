// VIPrimBuffer: the bounding boxes of the strips and of the whole buffer.
#include "vimath.h"
#include "viraster_types.h"
#include "vipackedvect.h"
#include "viprimbuffer.h"
#include "viprimvertex.h"

int VIPrimBuffer::CalcBVolumes(int numGroups, VIVect3 *groups)
{
    VIBBox materialBox, stripBox;
    int strip = 0;
    int firstMaterial = 1;
    VIQWord *p = data;

    for (int m = 0; m < numMaterials; m++) {
        int left = materials[m].strips;
        int firstStrip = 1;
        while (left) {
            int first = 1;
            int count = strips[strip].count;
            switch (type) {
            case PRIMBUFFER_VUNC:
            case PRIMBUFFER_PACKVUNC:
            case PRIMBUFFER_PACKVUNCG:
            case PRIMBUFFER_PACKVUNBW:
            case PRIMBUFFER_PACKVU:
                p += 2;
                break;
            default:
                return -1;
            }
            while (count) {
                switch (type) {
                case PRIMBUFFER_VUNC: {
                    VIVect3 at;
                    at = *(VIVect3 *)p;
                    stripBox.Bound(first, at);
                    p += 4;
                    break;
                }
                case PRIMBUFFER_PACKVUNC: {
                    VIVect3S16 *from = &((VIPrimVertexPackVUNC *)p)->at;
                    VIVect3 at;
                    at.Set(from->x * packScale.x, from->y * packScale.x, from->z * packScale.x);
                    stripBox.Bound(first, at);
                    p += 2;
                    break;
                }
                case PRIMBUFFER_PACKVUNCG: {
                    VIVect3S16 *from = &((VIPrimVertexPackVUNC *)p)->at;
                    VIVect3 at;
                    at.Set(from->x * packScale.x, from->y * packScale.x, from->z * packScale.x);
                    at += groups[((VIPrimVertexPackVUNC *)p)->group];
                    stripBox.Bound(first, at);
                    p += 2;
                    break;
                }
                case PRIMBUFFER_PACKVUNBW: {
                    VIVect3S16 *from = &((VIPrimVertexPackVUNC *)p)->at;
                    VIVect3 at;
                    at.Set(from->x * packScale.x, from->y * packScale.x, from->z * packScale.x);
                    stripBox.Bound(first, at);
                    p += 2;
                    break;
                }
                case PRIMBUFFER_PACKVU: {
                    VIVect3S16 *from = &((VIPrimVertexPackVUNC *)p)->at;
                    VIVect3 at;
                    at.Set(from->x * packScale.x, from->y * packScale.x, from->z * packScale.x);
                    stripBox.Bound(first, at);
                    p++;
                    break;
                }
                default:
                    return -1;
                }
                first = 0;
                count--;
            }
            switch (type) {
            case PRIMBUFFER_VUNC:
                p++;
                break;
            case PRIMBUFFER_PACKVUNC:
                p++;
                break;
            case PRIMBUFFER_PACKVUNCG:
                p++;
                break;
            case PRIMBUFFER_PACKVUNBW:
                p++;
                break;
            case PRIMBUFFER_PACKVU:
                p++;
                break;
            default:
                return -1;
            }
            strips[strip].box = stripBox;
            if (firstStrip) {
                materialBox = stripBox;
                firstStrip = 0;
            } else {
                materialBox.Union(materialBox, stripBox);
            }
            left--;
            strip++;
        }
        if (firstMaterial) {
            box = materialBox;
            firstMaterial = 0;
        } else {
            box.Union(box, materialBox);
        }
    }
    return 0;
}
