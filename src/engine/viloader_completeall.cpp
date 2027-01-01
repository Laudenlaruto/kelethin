// srs/VILoader: finishing and releasing the loader's transactions.
#include "viloader.h"

int VILoader::CompleteAll(VIScene &scene)
{
    while (current != waiting.End()) {
        if (Process(scene) < 0)
            return -1;
        if (progress)
            progress(progressData);
    }
    return 0;
}

int VILoader::ReleaseAllComplete(VIScene &scene)
{
    VIPool<VILoaderTrans> &pool = waiting;
    for (int i = pool.Begin(); i != pool.End();) {
        int next = pool.Next(i);
        if (pool[i].state == 3) {
            if (Release(i, scene) < 0)
                return -1;
        }
        i = next;
    }
    return 0;
}
