// srs/VILoader: the end of a transfer.
#include "viloader.h"

int VILoader::Release(int index, VIScene &scene)
{
    if (--waiting[index].users == 0) {
        if (waiting[index].resource) {
            int entry = known.Find(waiting[index].resource);
            if (entry != known.End()) {
                if (known.Erase(entry) < 0)
                    return -1;
            }
        }
        if (waiting[index].state == 3 && waiting[index].resource) {
            if (scene.ReleaseResource(waiting[index].resource) < 0)
                return -1;
        }
        if (current == index)
            current = waiting.Next(index);
        if (waiting.Erase(index) < 0)
            return -1;
    }
    return 0;
}

int VILoader::Complete(int index, VIScene &scene)
{
    if (waiting[index].state != 2)
        return -1;
    if (file.OpenObject(buffer + waiting[index].size, waiting[index].to) < 0)
        return -1;
    file.FileType(0xAB4F);
    if ((waiting[index].zone != -1 ? parser.ParseZoneResource(file, waiting[index].zone, scene) : parser.Parse(file, scene)) < 0)
        return -1;
    waiting[index].state = 3;
    if (waiting[index].resource && scene.ShareResource(waiting[index].resource) < 0)
        return -1;
    return file.Close() < 0 ? -1 : 0;
}
