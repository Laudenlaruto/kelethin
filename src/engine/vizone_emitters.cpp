// VIZone::QueryEmittersRoom.
#include "viscene.h"

int VIZone::QueryEmittersRoom(int room, VISceneEmitterQueryVars &vars)
{
    for (ptrint occup = rooms[room].first; occup != -1; occup = ((VIScene::VISceneOccup *)occup)->nextInRoom) {
        if (vars.scene->QueryEmittersActor(((VIScene::VISceneOccup *)occup)->actor, *vars.camera, vars.sphere, *vars.query) < 0) {
            return -1;
        }
    }
    return 0;
}
