// VIGUIObject: one object of a page of the online part: where it is, its textures, its light and its data.
#ifndef VIGUIOBJECT_H
#define VIGUIOBJECT_H

#pragma interface

#include "../ptrint.h"
#include "viui.h"
#include "viguidatamodel.h"

class VIWnd;
class VIWndGenericRenderer;
class VIGUIDataStore;

enum GUIType { GUITYPE_OBJECT, GUITYPE_TEXT, GUITYPE_TOGGLE, GUITYPE_EDIT, GUITYPE_BUTTON, GUITYPE_COMBOBOX };
enum VIGUISelectEffect { SELECTEFFECT_NONE, SELECTEFFECT_SCROLLLEFT, SELECTEFFECT_FADEALPHA, SELECTEFFECT_SELECTOR };    // the first and the last are guesses
enum VIGUITileSet { TILESET_NONE = -1, TILESET_PARCHMENT };
enum VIGUITileType { TILETYPE_NONE, TILETYPE_HORIZ, TILETYPE_VERT, TILETYPE_BOTH };

class VIGUIObject {
public:
    VIGUIObject(const char *name, GUIType type, VIWndGenericRenderer *renderer, VIGUIDataStore *store);
    void Initialize();
    static void CleanUp();
    void FillRectangle(const VIVect2I *corners, const VIColor32F *color, VIAlphaBlendMode mode);
    void SetName(const char *newName);
    const char *GetName();
    void SetGUIType(GUIType newType);
    GUIType GetGUIType();
    void SetGUIRenderer(VIWndGenericRenderer *newRenderer);
    void SetGUIDataStore(VIGUIDataStore *newStore);
    VIGUIDataModel *GetDataModel();
    void SetPosition(short newX, short newY);
    short GetX();
    short GetY();
    void SetSelectedX(short newX);
    void SetSize(short newWidth, short newHeight);
    void SetButtonPosition(short newX, short newY);
    short GetButtonX();
    short GetButtonY();
    void SetImageOffset(short newX, short newY);
    short GetImageOffsetX();
    short GetImageOffsetY();
    void SetDepthLevel(unsigned char level);
    unsigned char GetDepthLevel();
    void SetBGColor(VIColor32F color);
    void SetTileSet(VIGUITileSet set);
    void SetTileType(VIGUITileType type);
    void SetAlpha(float newAlpha);
    void SetAlphaTarget(float target);
    void SetSelectedAlpha(float newAlpha);
    void SetAlphaFadeVal(float value);
    void SetSelectEffect(VIGUISelectEffect effect);
    void SetSelected(bool on);
    int IsSelected();
    void AdjustAlpha();
    void AdjustX();
    bool HasTiles() const { return tileSet != -1; }     // ours

    static ptrint m_alphaFillMaterial;     // PC64: defined nowhere yet, port/data/tables.inc lacks it

    char name[32];              // 0x00
    GUIType type;               // 0x20
    VIWndGenericRenderer *renderer; // 0x24
    VIGUIDataModel *model;      // 0x28: owned
    VIGUIDataStore *store;      // 0x2C
    short x;                    // 0x30
    short y;                    // 0x32
    short targetX;              // 0x34
    short restX;                // 0x36: where it is while it is not selected
    short selectedX;            // 0x38
    short width;                // 0x3A
    short height;               // 0x3C
    int selectEffect;           // 0x40: VIGUISelectEffect
    int tileSet;                // 0x44: VIGUITileSet
    int tileType;               // 0x48: VIGUITileType
    unsigned char depthLevel;   // 0x4C
    VIUITexId texture;          // 0x50
    VIUITexId rollTexture;      // 0x54: while it is selected
    VIUITexId capTexture;       // 0x58
    int textureID;              // 0x5C: pictures of the dictionary instead
    int rollTextureID;          // 0x60
    int selected;               // 0x64
    short buttonX;              // 0x68
    short buttonY;              // 0x6A
    short imageX;               // 0x6C
    short imageY;               // 0x6E
    float alpha;                // 0x70
    float targetAlpha;          // 0x74
    float restAlpha;            // 0x78
    float selectedAlpha;        // 0x7C
    float alphaStep;            // 0x80
    VIColor32F background;      // 0x84

    virtual ~VIGUIObject();     // the table is at 0x94
    virtual void SetTexture(VIUITexId newTexture);
    virtual void SetRollTexture(VIUITexId newTexture);
    virtual void SetCapTexture(VIUITexId newTexture);
    virtual void SetTextureID(int id);
    virtual void SetRollTextureID(int id);
    virtual void Render(float time);
    virtual int OnKeyUp(int key);
    virtual int OnKeyDown(int key);
    virtual int HandleEvent(VIWnd *from, int message, ptrint a, ptrint b);
};

#ifdef VIGUIOBJECT_INLINE       // viguiobject_init.cpp: retail expands them in Initialize
inline void VIGUIObject::SetPosition(short newX, short newY)
{
    x = newX;
    y = newY;
    restX = newX;
}

inline void VIGUIObject::SetSize(short newWidth, short newHeight)
{
    width = newWidth;
    height = newHeight;
}

inline void VIGUIObject::SetImageOffset(short newX, short newY)
{
    imageX = newX;
    imageY = newY;
}

inline void VIGUIObject::SetAlpha(float newAlpha)
{
    alpha = newAlpha;
}
#endif

#endif
