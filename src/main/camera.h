// The game's camera (unit main/Camera).
#ifndef CAMERA_H
#define CAMERA_H

#include "item.h"

class GameObject;

class Camera {
public:
    Point3 swoopFrom;                   // 0x00
    Point3 swoopTo;                     // 0x0C
    Point3 target;                      // 0x18: what the camera looks at
    Point3 pos;                         // 0x24: the target as eased
    char pad30[4];
    int mode;                           // 0x34: 1 = the camera follows the players
    int f38;                            // 0x38
    int f3C;                            // 0x3C
    int f40;                            // 0x40
    int f44;                            // 0x44
    int f48;                            // 0x48
    int f4C;                            // 0x4C
    int f50;                            // 0x50
    int zoomLevel;                      // 0x54: which of the three distances (GetToggle)
    int prevZoomLevel;                  // 0x58
    int f5C;                            // 0x5C
    int f60;                            // 0x60
    int f64;                            // 0x64
    short yaw;                          // 0x68
    short curPitch;                     // 0x6A
    short levelPitch[3];                // 0x6C: the pitch of each zoom level
    short clearPitch;                   // 0x72: the pitch at which nothing hides the players
    short pitch;                        // 0x74
    short swoopFromYaw;                 // 0x76
    short swoopToYaw;                   // 0x78
    short swoopToPitch;                 // 0x7A
    short swoopFromPitch;               // 0x7C
    short zoomSteps[6];                 // 0x7E
    short targetYaw;                    // 0x8A
    float zoomDist;                     // 0x8C
    float zoomMag;                      // 0x90: how far the camera is zoomed, 0..1
    float settledMag;                   // 0x94: the last zoomMag of a zoom; when the number of players changes, zoomMag goes from it to 1
    float f98;                          // 0x98
    float f9C;                          // 0x9C
    float fA0;                          // 0xA0
    float maxHeight;                    // 0xA4: how high the target may lie
    float swoopTime;                    // 0xA8: how far the dialog swoop is, 0..1
    float swoopEase;                    // 0xAC: how much it slows down on the way
    float levelDist[3];                 // 0xB0
    float levelOther[3];                // 0xBC
    float playerScale;                  // 0xC8: 1 when the number of players has just changed, then it falls to 0
    float fCC;                          // 0xCC
    float fD0;                          // 0xD0
    float fD4;                          // 0xD4
    float fD8;                          // 0xD8
    float maxRise[3];                   // 0xDC: the fastest the pitch may rise at each zoom level
    float maxFall[3];                   // 0xE8
    char padF4[0xFC - 0xF4];
    float fFC;                          // 0xFC
    char hidden[4][4][6];               // 0x100: per player, direction and pitch step, whether something is in the way
    signed char f160;                   // 0x160
    signed char netCamPlayer;           // 0x161: the player the network camera follows
    short savedYaw;                     // 0x162
    short savedPitch;                   // 0x164
    char pad166[2];
    float savedZoom;                    // 0x168
    char noTargetUpdates;               // 0x16C: frames in which the target stays where it is
    char cutWasActive;                  // 0x16D: frames since a cut scene, counted down from 5
    signed char f16E;                   // 0x16E: local players alive when the view was last set up
    char pad16F[1];
    float savedPos[3];                  // 0x170

    Camera();
    int AdvanceDialogSwoop(int n, float *out);
    short GetYaw();
    short GetPitch();
    float GetZoomDistance();
    void Reset(int a, int b);
    void Push();
    int Save(char *p);                      // writes the camera's part of a saved game, returns its size
    int Load(char *p);
    void Update();
    void doDebugCam();
    int obtainTarget(Point3 *out);
    void doUserYaw();
    void doAutoPitch();
    void StartDialogSwoop(GameObject *obj, int flip);
    void playerCountChanged();
    void doNormalCam();
    void checkYawReset();
    int determineBestController();
    void doUserZoom();
    void SetMaxHeight(float h);
    void SetPitchAtLevel(int level, int p);
    void doInnorukCam();
    void Pop();
    void SetMode(int mode);
    void SetYaw(int v);
    void SetPitch(int v);
    void SetZoomDistance(float d);
    void DisableZooming();
    void ChangeNetCam(int dir);
    void SetDistanceAtLevel(int level, float d);
    void BuildMatrix(float x, float y, float z, Point3 *out);
    int clampZoomMag();
    void enforceMaxSpeed(Point3 *v);
    int GetSaveFootPrint();                 // the size of the camera's part of a saved game
    void SetCutWasActive();
    int GetTargetNum();                     // the player the camera is following
    int GetToggle();
    int GetMode();
    void SetNoTargetUpdates(int v);
    Point3 GetLastTarget();
};

extern Camera *gameCam;

#endif
