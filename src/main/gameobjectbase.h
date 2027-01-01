// GameObject, the base of every object in the world, by itself: for the files that need no more than it. creature.h and
// gameobject.h include this one.
#ifndef GAMEOBJECTBASE_H
#define GAMEOBJECTBASE_H

#include "point.h"
#include "list.h"
#include "new.h"

struct _modelHeader;
class GameObject;

struct AnimEvent {
    float time;                 // 0x00
    char flags;                 // 0x04
    char pad05[3];
};

struct AnimData {
    char pad00[0x14];
    AnimEvent events[4];        // 0x14
};

// The base of every object in the world. 0x4C bytes: the fields below, then the
// vtable pointer at 0x48 (GCC 2 puts it after the members of the first class
// with virtual functions). The member types matter beyond their size: the
// compiler-generated copy constructor (used by clone()) copies member by member,
// and its instruction schedule depends on the types (the two pointers below were
// identified that way).
class GameObject {
public:
    // An array of these, indexed by animation.
    struct resourceMap {
        char *id;               // the file's name; the first one's is the lump they are in
        AnimData *anim;
    };

    ListHead list00;            // 0x00: list memberships (roles not identified yet)
    ListHead list04;            // 0x04: its place in a run list (runList and the medium and slow ones)
    ListHead list08;            // 0x08
    int flags;                  // 0x0C: bit 1 deletable, bit 5 charmable, bit 14 dying
    Point3 pos;                 // 0x10
    float radius;               // 0x1C
    float height;               // 0x20
    resourceMap *resources;     // 0x24
    char c28;                   // 0x28
    char c29;                   // 0x29
    char **tags;                // 0x2C: "key=value" strings, null-terminated (a pointer, as the clones' copy shows)
    float speedZ;               // 0x30: how fast it rises, in units a second
    char *name;                 // 0x34: the name objectCreateByName gave it (a pointer, as the clones' copy shows)
    short heading;              // 0x38
    float f3C;                  // 0x3C
    float f40;                  // 0x40
    unsigned int seed;          // 0x44: eRand() state

    GameObject();                       // the subclasses' implicit constructors need one; not defined
    GameObject(Point3 pos, resourceMap *res, char **tags);

    // _vt$10GameObject, in order (8-byte entries; 0x00 is the type info)
    virtual ~GameObject();                                              // 0x08
#ifdef GAMEOBJECT_NEW                    // createbyname.cpp
    void *operator new(__SIZE_TYPE__ size) throw() { return blockAlloc(size); }
#endif
#ifdef GAMEOBJECT_MEMORY                 // stubs5.cpp, gameobjectnewdelete.cpp: the functions themselves
    void *operator new(__SIZE_TYPE__ size);
    void operator delete(void *p);
#else
    void operator delete(void *p) { blockFree(p); }                     // deleting destructors call blockFree
#endif
    virtual void msg_hurt(float damage, GameObject *from, int kind);    // 0x10
    virtual void msg_trigger(int id);                                   // 0x18
    virtual void msg_run();                                             // 0x20
    virtual void msg_draw();                                            // 0x28
    virtual void msg_collision(GameObject *other);                      // 0x30
    virtual void msg_route(int restart);                                // 0x38
    virtual int msg_load(char *buf);                                    // 0x40
    virtual int msg_save(char *buf);                                    // 0x48
    virtual void msg_collisionWorld(Point3 where);                      // 0x50
    virtual void msg_moveCollision(GameObject **others);                // 0x58
    virtual void msg_alert(int kind, float radius, Point3 where, GameObject *who);  // 0x60
    virtual int msg_getPokeName(unsigned short *buf, int who);          // 0x68
    virtual void msg_poke(int who);                                     // 0x70
    virtual GameObject *clone();                                        // 0x78
    virtual _modelHeader *getModel();                                   // 0x80
    // Retail's GameObject vtable ends here; Creature, Trigger and Projectile each start their own slots at 0x88.

    int genericMove(Point3 delta, GameObject *other);
    unsigned int eRand();
    float eRandf();                     // in [0, 1)
    void eRandv(Point3 *v);             // a random point in the unit sphere
    Point3 eRandv();
    char *findTagString(char *key, int index);
    int findTagInt(char *key, int def);
    float findTagFloat(char *key, int def);
    void removeTag(char *key);
    void setResource(resourceMap *map);
};

#ifdef FAYDARK_PC
typedef char ListSafeIteratorLooksAtTheFlags[__builtin_offsetof(GameObject, flags) == __builtin_offsetof(ListObject, flags) ? 1 : -1];
template <class T, bool isObject> struct FirstListOf {
    static ListHead *of(T *o) { return o ? &static_cast<GameObject *>(o)->list00 : 0; }
};
template <class T> struct FirstListOf<T, false> {
    typedef char whereIsItsFirstList[!__is_polymorphic(T) && sizeof(T) ? 1 : -1];
    static ListHead *of(T *o) { return (ListHead *)o; }
};
template <class T> struct FirstList : FirstListOf<T, __is_base_of(GameObject, T)> {};
#endif

#endif
