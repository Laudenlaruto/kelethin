// Vehicle::msg_draw (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"
#include "vecptr.h"


extern char modelClippingOn;

// Draws the body, then whoever sits in each seat, turned by their angles and placed at the seat.
void Vehicle::msg_draw()
{
    Matrix34 m;
    Point3 t;
    m.m[0] = orient.m[0];
    m.m[1] = orient.m[1];
    m.m[2] = orient.m[2];
    m.m[3] = orient.m[3];
    m.m[4] = orient.m[4];
    m.m[5] = orient.m[5];
    m.m[6] = orient.m[6];
    m.m[7] = orient.m[7];
    m.m[8] = orient.m[8];
    m.m[9] = pos.x;
    m.m[10] = pos.y;
    m.m[11] = pos.z;
    modelClippingOn = 1;
    modelDraw(model, texture, 1, pos, &m, 0, drawFlags, 0, 0);
    modelResetOptionalParams();
    for (int i = 0; i < 4; i++) {
        if (riders[i]) {
            m.m[0] = orient.m[0];
            m.m[1] = orient.m[1];
            m.m[2] = orient.m[2];
            m.m[3] = orient.m[3];
            m.m[4] = orient.m[4];
            m.m[5] = orient.m[5];
            m.m[6] = orient.m[6];
            m.m[7] = orient.m[7];
            m.m[8] = orient.m[8];
            matRot(&m, 2, (short)(int)(riders[i]->yaw / 180.0f * 32767.0f));
            matRot(&m, 0, (short)(int)(riders[i]->pitch / 180.0f * 32767.0f));
            matTransform(&t, &orient, &seatOffset[i]);
            add(&t, &pos, &t);
            m.m[9] = t.x;
            m.m[10] = t.y;
            m.m[11] = t.z;
            modelDraw(riders[i]->model, riders[i]->texture, 1, t, &m, 0, riders[i]->chunks, 0, 0);
            modelResetOptionalParams();
        }
    }
}
