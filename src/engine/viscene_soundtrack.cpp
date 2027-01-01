// VIScene::SetSoundTrack: the music of the place, by day and by night: loading it, and fading from one to the next.
#include "../ptrint.h"
#include "vipicksegment.h"
#include "viloader.h"

int VIScene::SetSoundTrack(VICamera &camera, VILoader &loader, int priority)
{
    VITerrainProfileBlend blend;
    int index;
    VIPickSegment segment;
    int current;                // the profile that counts most, later the state of a track
    float weight;
    int i;
    float volume;

    world.CalcProfileBlend(camera.Location(), blend);
    for (i = 0; i < 4; i++) {
        if (i == 0 || weight < blend.weights[i]) {
            weight = blend.weights[i];
            current = i;
        }
    }
    int flags = GetEnvFlags(camera.Location());
    int profile = world.profiles[blend.profiles[current]].weather;
    int night = hour < 5.0f || hour > 20.0f ? 1 : 0;
    int track = soundTrack.tracks[profile][night];

    long now = time - soundTrack.changed;
    if (now > soundTrack.fadeTime || soundTrack.first) {
        if (track != soundTrack.states[0].track) {
            if (soundTrack.states[1].handle != -1)
                sound->Stop(soundTrack.states[1].handle);
            if (soundTrack.states[1].transfer != -1)
                loader.Release(soundTrack.states[1].transfer, *this);
            if (soundTrack.states[1].sound != -1)
                sound->ReleaseSound(soundTrack.states[1].sound, *dictionary);
            if (soundTrack.states[0].sound != -1) {
                soundTrack.states[0].state = VISceneSoundTrackState::FADE_OUT;
                soundTrack.states[0].time = time;
                soundTrack.states[0].from = soundTrack.states[0].volume;
            }
            soundTrack.states[1].Clear();
            soundTrack.states[1] = soundTrack.states[0];
            soundTrack.states[0].Clear();
            soundTrack.states[0].track = track;
            soundTrack.changed = time;
        }
    }

    if (soundTrack.states[0].transfer != -1) {
        if (loader.IsComplete(soundTrack.states[0].transfer)) {
            if (dictionary->FindTyped(track, VIRESOURCE_SOUND, index)) {
                sound->ShareSound(index);
                sound->Sound(index)->AsXm()->SetRepeat(1);
                soundTrack.states[0].sound = index;
                loader.Release(soundTrack.states[0].transfer, *this);
                soundTrack.states[0].transfer = -1;
            } else {
                return -1;
            }
        }
    } else if (soundTrack.states[0].sound == -1) {
        if (dictionary->FindTyped(track, VIRESOURCE_SOUND, index)) {
            sound->ShareSound(index);
            sound->Sound(index)->AsXm()->SetRepeat(1);
            soundTrack.states[0].sound = index;
        } else if (loader.IsResourceAvailable(priority, track)) {
            soundTrack.states[0].transfer = loader.Load(priority, track);
            if (soundTrack.states[0].transfer < 0)
                return -1;
        }
    }

    for (i = 0; i < 2; i++) {
        if (soundTrack.states[i].handle != -1) {
            current = soundTrack.states[i].state;
            if (current < VISceneSoundTrackState::DONE) {
                if (current > VISceneSoundTrackState::NONE) {
                    now = time;
                    float part = (float)(now - soundTrack.states[i].time);
                    part /= (float)soundTrack.fadeTime;
                    part = LESSER(GREATER(part, 0.0f), 1.0f);
                    volume = current == VISceneSoundTrackState::FADE_OUT ? 0.0f : soundTrack.volume;
                    volume -= soundTrack.states[i].from;
                    volume *= part;
                    volume += soundTrack.states[i].from;
                    soundTrack.states[i].volume = volume;
                    if (part == 1.0f) {
                        if (soundTrack.states[i].state == VISceneSoundTrackState::FADE_OUT)
                            soundTrack.states[i].state = VISceneSoundTrackState::DONE;
                        else if (soundTrack.states[i].state == VISceneSoundTrackState::FADE_IN)
                            soundTrack.states[i].state = VISceneSoundTrackState::NONE;
                    }
                }
            }
            volume = soundTrack.states[i].volume;
            volume *= atmosphere.Quiet();
            volume *= atmosphere.Quiet();
            volume *= atmosphere.Quiet();
            volume *= soundTrack.outdoors;
            if (flags & 15)
                volume = 0.0f;
            sound->SetVolume(soundTrack.states[i].handle, volume);
        }
    }
    for (i = 0; i < 2; i++) {
        if (soundTrack.states[i].state == VISceneSoundTrackState::DONE) {
            if (soundTrack.states[i].handle != -1)
                sound->Stop(soundTrack.states[i].handle);
            if (soundTrack.states[i].transfer != -1)
                loader.Release(soundTrack.states[i].transfer, *this);
            if (soundTrack.states[i].sound != -1)
                sound->ReleaseSound(soundTrack.states[i].sound, *dictionary);
            soundTrack.states[i].Clear();
        }
    }
    for (i = 0; i < 2; i++) {
        if (soundTrack.states[i].handle == -1 && soundTrack.states[i].sound != -1) {
            index = soundTrack.states[i].sound;
            if (sound->Sound(index)->AsXm()->IsCached()) {
                soundTrack.states[i].handle = sound->Play(index, 0, VISOUNDCLASS_EFFECT);
                if (soundTrack.first) {
                    soundTrack.states[i].volume = 1.0f;
                    soundTrack.first = 0;
                } else {
                    soundTrack.states[i].volume = 0.0f;
                }
                soundTrack.states[i].from = soundTrack.states[i].volume;
                soundTrack.states[i].state = VISceneSoundTrackState::FADE_IN;
                soundTrack.states[i].time = time;
                volume = soundTrack.states[i].volume;
                volume *= atmosphere.Quiet();
                volume *= atmosphere.Quiet();
                volume *= atmosphere.Quiet();
                volume *= soundTrack.outdoors;
                if (flags & 15)
                    volume = 0.0f;
                sound->SetVolume(soundTrack.states[i].handle, volume);
            }
        }
    }

    if (flags & 15) {
        if (soundTrack.muffledHandle == -1 && soundTrack.muffled != -1) {
            soundTrack.muffledHandle = sound->Play(soundTrack.muffled, 0, VISOUNDCLASS_EFFECT);
            sound->SetVolume(soundTrack.muffledHandle, 0.7f);
        }
    } else if (soundTrack.muffledHandle != -1) {
        sound->Stop(soundTrack.muffledHandle);
        soundTrack.muffledHandle = -1;
    }
    return 0;
}
