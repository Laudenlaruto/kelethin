// VIScene::UpdateSoundEmitters: starts, places and stops the sounds and the music that stand in the world.
#include "viscene.h"
#include "visounddevice.h"
#include "vifile.h"
#include "vicamera.h"

extern "C" {
char *strcpy(char *to, const char *from);
char *strcat(char *to, const char *from);
}

int VIScene::UpdateSoundEmitters(VICamera &camera)
{
    VIEmitterQuery query;
    int i;

    if (VIFile::IsIopStreamingEnabled()) {
        query.Init(32, VISPRITE_STREAM_AUDIO);
        if (QueryEmittersAtLocation(camera, query) >= 0) {
            int best = -1;
            int priority = 0;
            for (i = query.entries.Begin(); i != query.entries.End(); i = query.entries.Next(i)) {
                int sprite = query.entries[i].sprite;
                if (((VIStreamAudioSprite *)sprites[sprite])->GetPriority() >= priority) {
                    best = sprite;
                    priority = ((VIStreamAudioSprite *)sprites[sprite])->GetPriority();
                }
            }
            if (best >= 0) {
                if (music != best || ((VIStreamAudioSprite *)sprites[best])->IsLooping()) {
                    char path[256];
                    strcpy(path, "Music\\");
                    music = best;
                    strcat(path, ((VIStreamAudioSprite *)sprites[best])->GetRelativePathname());
                    sound->PlayBgm(1, path);
                }
            } else {
                music = -1;
                sound->StopBgm(1);
            }
        }
    }

    query.Init(32, VISPRITE_SOUND);
    int found = 1;
    if (QueryEmittersAtLocation(camera, query) < 0)
        found = 0;
    if (found) {
        i = query.entries.Begin();
        while (i != query.entries.End()) {
            int sprite = query.entries[i].sprite;
            if (((VISoundSprite *)sprites[sprite])->stamp != soundStamp - 1) {
                int handle = sound->Play(((VISoundSprite *)sprites[sprite])->sound, 0, VISOUNDCLASS_EFFECT);
                ((VISoundSprite *)sprites[sprite])->handle = handle;
                if (handle <= 0) {
                    i = query.entries.Next(i);
                    continue;
                }
            }
            VIVect3 to;
            VIVect3 right;
            to.x = camera.Location().x - ((VIActor *)query.entries[i].actor)->location.x;
            to.y = 0.0f;
            to.z = camera.Location().z - ((VIActor *)query.entries[i].actor)->location.z;
            right.x = camera.Direction().z;
            right.y = 0.0f;
            right.z = -camera.Direction().x;
            to.Normalize();
            right.Normalize();
            float pan = to.x * right.x + to.z * right.z;
            VISoundSprite *heardSprite = ((VISoundSprite *)sprites[sprite]);
            float distance = camera.Location().Distance(((VIActor *)query.entries[i].actor)->location) / (((VIActor *)query.entries[i].actor)->scale * ((VISoundSprite *)sprites[sprite])->sphere.r);
            switch (heardSprite->AttenuationMode()) {
            case VISoundSprite::ATTENUATE_0:
                break;
            case VISoundSprite::ATTENUATE_1:
                distance = distance * distance * distance * distance;
                break;
            case VISoundSprite::ATTENUATE_2:
                distance = 1.0f - distance;
                distance = distance * distance * distance * distance;
                distance = 1.0f - distance;
                break;
            }
            sound->SetVolume(heardSprite->handle, (1.0f - distance) * heardSprite->volume);
            sound->SetPan(heardSprite->handle, heardSprite->IsPanEnabled() ? pan : 0.0f);
            ((VISoundSprite *)sprites[sprite])->stamp = soundStamp;
            i = query.entries.Next(i);
        }
    }

    for (i = 0; i < 32; i++) {
        if (heard[i] != -1) {
            int exists = 0;
            for (int k = sprites.Begin(); k != sprites.End(); k = sprites.Next(k)) {
                if (k == heard[i]) {
                    exists = 1;
                    break;
                }
            }
            if (exists) {
                VISoundSprite *old = ((VISoundSprite *)sprites[heard[i]]);
                if (old->stamp != soundStamp)
                    sound->Stop(old->handle);
            }
            heard[i] = -1;
        }
    }
    if (found) {
        int n = 0;
        for (i = query.entries.Begin(); i != query.entries.End(); i = query.entries.Next(i))
            heard[n++] = query.entries[i].sprite;
    }
    return 0;
}
