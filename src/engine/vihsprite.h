// VIHSprite: a hierarchy of nodes that animations move, and VIHSpriteAnim, an animation.
#ifndef VIHSPRITE_H
#define VIHSPRITE_H

#include "visprite.h"
#include "vicontainers.h"

// Four numbers in 16 bits each.
struct VIPackedQuat {
    VIPackedQuat() { x = 0; y = 0; z = 0; w = 0; }
    VIPackedQuat &operator=(const VIPackedQuat &q) { x = q.x; y = q.y; z = q.z; w = q.w; return *this; }
    void Pack(const VIQuat &q, float scale);        // vihspriteframe_pack.cpp

    short x, y, z, w;
};

struct VIHSpritePackFrame {
    VIPackedQuat rotation;      // 0x00: in 1/32767
    VIPackedQuat location;      // 0x08: the scale and the position, in 1/512
};

// A place, a turn and a size.
class VIHSpriteFrame {
public:
    VIHSpriteFrame() { rotation.x = 0.0f; rotation.y = 0.0f; rotation.z = 0.0f; rotation.w = 1.0f; scale = 1.0f; position.Set(0.0f, 0.0f, 0.0f); }

    void Pack(VIHSpritePackFrame &pack);
    void UnpackPlace(const VIPackedQuat &place)
    {
        scale = place.x * (1.0f / 512.0f);
        position.x = place.y * (1.0f / 512.0f);
        position.y = place.z * (1.0f / 512.0f);
        position.z = place.w * (1.0f / 512.0f);
    }
    void Unpack(const VIHSpritePackFrame &pack)
    {
        rotation.x = pack.rotation.x * (1.0f / 32767.0f);
        rotation.y = pack.rotation.y * (1.0f / 32767.0f);
        rotation.z = pack.rotation.z * (1.0f / 32767.0f);
        rotation.w = pack.rotation.w * (1.0f / 32767.0f);
        UnpackPlace(pack.location);
    }
    void Move(const VIVect3 &a, const VIVect3 &b, float t)
    {
        position = b;
        position -= a;
        position *= t;
        position += a;
    }
    static float Lerp(float a, float b, float t) { return a + (b - a) * t; }
    void Interpolate(const VIHSpriteFrame &a, const VIHSpriteFrame &b, float t)
    {
        rotation.Slerp(a.rotation, b.rotation, t);
        scale = Lerp(a.scale, b.scale, t);
        position = b.position;
        position -= a.position;
        position *= t;
        position += a.position;
    }

    VIQuat rotation;            // 0x00
    float scale;                // 0x10
    VIVect3 position;           // 0x14
};

enum VIHSpriteAnimFormat { VIHSPRITEANIM_FRAMES, VIHSPRITEANIM_PACKED };

class VIHSpriteAnim : public VIResource {
public:
    struct Node {
        int refID;              // 0x00: which node of the sprite, by the sprite's VIRefMap
        int firstFrame;         // 0x04
    };
    struct Key {
        float frame;            // 0x00
        int id;                 // 0x04: of the trigger
    };

    VIHSpriteAnim();
    int GetNodeFrame(int node, int frame, VIHSpriteFrame &value);
    int CalcDataSize();
    ~VIHSpriteAnim();
    int Init(VIHSpriteAnimFormat newFormat, int newTracks, int newFrames, int newTriggers, float newRate, float newSpeed, VIPlaybackType newType);
    int Clear();
    int GetNumFramesPerNode() const;
    float GetPlayRate() const;
    int SetPlayRate(float rate);
    float GetPlaySpeed() const;
    int SetPlaySpeed(float speed);
    VIPlaybackType GetPlayMode() const;
    int SetPlaybackType(VIPlaybackType type);
    int GetNodeRefID(int node);
    int SetNodeRefID(int node, int refID);
    int SetNodeFrame(int node, int frame, VIHSpriteFrame &value);
    int SetNodeFrame(int node, int frame, VIHSpritePackFrame &value);
    int SetKeyframe(int key, int trigger, float time);
    int Allocate();
    int Size() const { return dataSize + sizeof(VIHSpriteAnim); }

    VIHSpriteAnimFormat format; // 0x08
    int nodeCount;              // 0x0C
    int frameCount;             // 0x10: per node
    int triggerCount;           // 0x14
    float playRate;             // 0x18
    float playSpeed;            // 0x1C
    VIPlaybackType type;        // 0x20
    Node *nodes;                // 0x24
    void *frames;               // 0x28: VIHSpriteFrame or VIHSpritePackFrame, by the format
    Key *triggers;              // 0x2C
    int dataSize;               // 0x30
    char *data;                 // 0x34: the memory that the three are in
};

struct VIHSpriteNode {
    VIHSpriteNode() { parent = -1; child = -1; next = -1; level = 0; }

    int parent;                 // 0x00
    int child;                  // 0x04: the first one, -1 for a leaf
    int next;                   // 0x08: of the same parent
    int level;                  // 0x0C: of detail
    VIHSpriteFrame frame;       // 0x10: as it moves, in its parent
    VIMatrix44 place __attribute__((aligned(16)));      // 0x30: in the sprite
    VIVect3 size;               // 0x70: SetNodeFixScale
    VIHSpriteFrame bindPlace;   // 0x7C: in the sprite, as it was modelled
    VIMatrix44 fromBind __attribute__((aligned(16)));   // 0xA0
    VIHSpriteFrame bind;        // 0xE0: in its parent
};

struct VIHSpriteAttachment {
    int sprite;                 // 0x00
    int node;                   // 0x04: -1: the sprite itself has the weights of the nodes
};

// An animation that is played.
struct VIHSpritePlay {
    int animation;              // 0x00
    VIPlaybackType type;        // 0x04
    int interpolates;           // 0x08
    int blend;                  // 0x0C
    long blendStart;            // 0x10
    long blendTime;             // 0x18
    float blendPart;            // 0x20
    float rate;                 // 0x24: GetPlayRate()
    float speed;                // 0x28: GetPlaySpeed()
    int frame;                  // 0x2C
    int nextFrame;              // 0x30
    float elapsed;              // 0x34
    float part;                 // 0x38: of the way to the next frame
    int unknown3C;
    long time;                  // 0x40
    float duration;             // 0x48
    float step;                 // 0x4C
    int nodeCount;              // 0x50
    int firstNode;              // 0x54: in playNodes
    int lastNode;               // 0x58
    int unknown5C;
};

enum VIHSpriteNodeState { NODE_PLAYS, NODE_FREEZE, NODE_FROZEN };

struct VIHSpritePlayNode {
    VIHSpriteNodeState state;   // 0x00
    int node;                   // 0x04
    int firstFrame;             // 0x08
    VIHSpriteFrame frozen;      // 0x0C
};

struct VIHSpriteTrigger {
    VIHSpriteTrigger() { id = 0; tripped = 0; time = 0; }

    int id;                     // 0x00
    int tripped;                // 0x04
    long time;                  // 0x08
};

// The distances up to which the levels of detail go.
struct VIHSpriteLOD {
    VIHSpriteLOD() { count = 0; }

    int count;                  // 0x00
    float distances[3];         // 0x04
};

class VIHSprite : public VISprite {
public:
    VIHSprite();
    virtual ~VIHSprite();
    virtual int Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags);
    virtual int Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide);
    virtual int Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster);
    virtual int QueryEmitters(VIScene &scene, const VIMatrix44 &world, VIEmitterQuery &query);
    virtual int QueryIntersection(const VIBBox &box, VIQueryTriList &triangles, const VIMatrix44 &world, VIScene &scene);
    virtual int Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold);
    virtual int Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide);
    int Clear();
    int SetNodeBindPose(int node, const VIQuat &rotation, float scale, const VIVect3 &position);
    int CalcNodeTransform(int node, VIMatrix44 &world, VIScene &scene, VIMatrix44 &result);
    int AddPlay(int animation, VIPlaybackType type, float speed, VIScene &scene);
    int ErasePlay(int index, VIScene &scene);
    int FreezePlayback(int index, VIScene &scene);
    int SetPlayFrame(int index, float frame, VIScene &scene);
    int StopCenterTransformBlend(VIScene &scene);
    int Add(int parent);
    int UpdateCenterTransform(VIScene &scene);
    int InterpTransAboutCenter(VIScene &scene, VIVect3 &at, VIHSpriteFrame &frame);
    int ProcessPlayList(int level, VIScene &scene);
    int ProcessPlayTiming(int index, VIScene &scene);
    int ProcessHierarchy(int node, VIMatrix44 &parent);
    int ProcessUpHierarchy(int index);
    int SetBlendMatrices(VIRaster &raster);
    int SyncTiming(int index, int with, VIScene &scene);
    int PrecalcPlayback(int index);
    int CalcLODLevelIndex(const VIMatrix44 &matrix);
    int CalcLODLevelIndex(VIPickSegment &segment, VIRaster &raster);
    int Init();
    int Size();
    int Root();
    int End();
    int First(int i);
    int Last(int i);
    int Next(int i);
    int Prev(int i);
    int Parent(int i);
    int IsLeaf(int i);
    int GetNodeBindPose(int i, VIQuat &rotation, float &scale, VIVect3 &position);
    int SetNodeFixScale(int i, const VIVect3 &scale);
    int GetNodeFixScale(int i, VIVect3 &scale);
#ifdef VIHSPRITE_FINDTRIGGER    // vihsprite_timing.cpp, where retail expands it
    int FindTrigger(int id, int &index)
    {
        for (int i = 0; i < triggers.Size(); i++) {
            if (triggers[i].id == id) {
                index = i;
                return 1;
            }
        }
        return 0;
    }
#else
    int FindTrigger(int id, int &index);
#endif
    int HasTripped(int i);
    int ResetTrigger(int i);
    int AttachSkin(int sprite, VIScene &scene);
    int Attach(int sprite, int node, VIScene &scene);
    int Detach(int index, VIScene &scene);
    int GetNumAttach() const;
    int GetFirstAttach() const;
    int GetNextAttach(int index) const;
    int GetPrevAttach(int index) const;
    int GetLastAttach() const;
    int GetAttachSprite(int i) const;
    int GetAttachNode(int i) const;
    int AddPlay(int animation, VIScene &scene);
    int AddPlay(int animation, VIPlaybackType type, VIScene &scene);
    int AddPlayWithSync(int anim, int sync, VIScene &scene);
    int AddInterpolatedPlay(int animation, VIPlaybackType type, float speed, int time, VIScene &scene);
    int AddInterpolatedPlayWithSync(int animation, int with, int time, VIScene &scene);
    int EraseAllPlay(VIScene &scene);
    int StopPlayback(int play, VIScene &scene);
    int StopPlaybackAtCycle(int play, VIScene &scene);
    int StopAllPlayback(VIScene &scene);
    int IsPlaybackStopped(int i);
    int IsBlendComplete(int i, VIScene &scene);
    int GetPlayAnimation(int i);
    int SetPlaySpeed(int index, float speed);
    float GetPlaySpeed(int i);
    int SetPlayRate(int i, float rate);
    float GetPlayRate(int i);
    int SetCenterTransform(VIVect3 &newCenter, const VIVect3 &rotation, float scale, const VIVect3 &position, VIScene &scene);
    int BlendToCenterTransform(VIVect3 &center, const VIVect3 &turn, float size, const VIVect3 &place, int time, VIScene &scene);
    int IsCenterTransformBlending(VIScene &scene);
    int IsCenterTransformBlendComplete(VIScene &scene);
    int AddRoot();
    int Process(int level, VIScene &scene);
    int CalcTransAboutCenter(const VIMatrix44 &transform, VIScene &scene, VIMatrix44 &result);
    int SetBindPose();
    int ProcessHierarchy();
    int GetDefaultAnim();
#ifdef VIHSPRITE_DEFAULTSCALE   // viwalkcontrol_process.cpp, where retail expands it; the function itself is in vihsprite_2.cpp
    float GetDefaultScale() const { return scale; }
#else
    float GetDefaultScale() const;
#endif

    VIVector<VIHSpriteNode> nodes;      // 0x040
    VIVector<VIMatrix44> matrices;      // 0x04C: for the skin
    VIArray<VIHSpriteTrigger> triggers; // 0x058
    VIPool<VIHSpriteAttachment> attachments;    // 0x060
    VIPool<VIHSpritePlay> plays;        // 0x078
    VIPool<VIHSpritePlayNode> playNodes;    // 0x090
    VIHSpriteLOD lod;           // 0x0A8
    long time;                  // 0x0B8
    long centerTime;            // 0x0C0
    long processTime;           // 0x0C8
    float scale;                // 0x0D0
    VIVect3 centers[2];         // 0x0D4: the last one and the next one
    VIHSpriteFrame frames[2];   // 0x0EC: the same for its turn, size and place
    int blendTime;              // 0x12C: 0 while it does not go from one to the other
    long blendStart;            // 0x130
    VIMatrix44 centerTransform __attribute__((aligned(16)));    // 0x140
    int refMap;                 // 0x180: a VIRefMap, -1 for none
    int animation;              // 0x184: -1 for none
};

#endif
