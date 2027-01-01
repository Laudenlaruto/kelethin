// VIBattleMusic: one piece of music, loaded, played and faded out.
#ifndef VIBATTLEMUSIC_H
#define VIBATTLEMUSIC_H

class VIScene;

class VIBattleMusic {
public:
    VIBattleMusic();
    ~VIBattleMusic();
    int Init(VIScene *newScene);
    void Free();
    int Preload(int number);
    void Unload();
    int Play(int number);
    void Stop(bool now);
    void StopNow();
    int Process();
    int Track() const { return piece; }     // ours

    VIScene *scene;             // 0x00
    int piece;                  // 0x04
    int state;                  // 0x08
    float volume;               // 0x0C
    float step;                 // 0x10
    int quick;                  // 0x14
    int sound;                  // 0x18
    int handle;                 // 0x1C
};

#endif
