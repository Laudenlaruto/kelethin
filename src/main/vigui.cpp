// VIGUI* one-field accessors (8-byte functions).
#include "../engine/viguitext.h"
#include "../engine/viguipagebuilder.h"

class VIGUITexture;

class VIGUITextureSet {
public:
    VIGUITextureSet();
    void AddTexture(VIGUITexture *tex, unsigned char n);
    VIGUITexture *GetCurrentTexture();
};
VIGUITextureSet::VIGUITextureSet() {}
void VIGUITextureSet::AddTexture(VIGUITexture *tex, unsigned char n) {}
VIGUITexture *VIGUITextureSet::GetCurrentTexture() { return 0; }

void VIGUIText::SetEllipses(bool on) { ellipses = on; }
void VIGUIText::SetPasswordMode(bool on) { password = on; }
VIGUIStringDataModel *VIGUIText::GetStringDataModel() { return (VIGUIStringDataModel *)model; }
int VIGUIText::OnKeyUp(int key) { return 0; }
void VIGUIText::SetShadow(bool on) { shadow = on; }
void VIGUIText::SetAlignment(VIGUITextAlignment newAlignment) { alignment = newAlignment; }
void VIGUIText::SetWrapMode(bool on) { wrap = on; }

void VIGUIObject::SetGUIType(GUIType newType) { type = newType; }
GUIType VIGUIObject::GetGUIType() { return type; }
void VIGUIObject::SetGUIRenderer(VIWndGenericRenderer *newRenderer) { renderer = newRenderer; }
void VIGUIObject::SetGUIDataStore(VIGUIDataStore *newStore) { store = newStore; }
void VIGUIObject::SetAlphaFadeVal(float step) { alphaStep = step; }
const char *VIGUIObject::GetName() { return name; }
void VIGUIObject::SetSelectedX(short newX) { selectedX = newX; }
void VIGUIObject::SetSelectEffect(VIGUISelectEffect newEffect) { selectEffect = newEffect; }
short VIGUIObject::GetX() { return x; }
short VIGUIObject::GetY() { return y; }
void VIGUIObject::SetTileSet(VIGUITileSet set) { tileSet = set; }
void VIGUIObject::SetTileType(VIGUITileType newType) { tileType = newType; }
short VIGUIObject::GetButtonX() { return buttonX; }
short VIGUIObject::GetButtonY() { return buttonY; }
short VIGUIObject::GetImageOffsetX() { return imageY; }     // retail reads 0x6E in both
short VIGUIObject::GetImageOffsetY() { return imageY; }
void VIGUIObject::SetDepthLevel(unsigned char level) { depthLevel = level; }
unsigned char VIGUIObject::GetDepthLevel() { return depthLevel; }
void VIGUIObject::SetTexture(VIUITexId newTexture) { texture = newTexture; }
void VIGUIObject::SetRollTexture(VIUITexId newTexture) { rollTexture = newTexture; }
void VIGUIObject::SetCapTexture(VIUITexId newTexture) { capTexture = newTexture; }
void VIGUIObject::SetTextureID(int id) { textureID = id; }
void VIGUIObject::SetRollTextureID(int id) { rollTextureID = id; }
void VIGUIObject::SetAlphaTarget(float newAlpha) { targetAlpha = newAlpha; }
void VIGUIObject::SetSelectedAlpha(float newAlpha) { selectedAlpha = newAlpha; }
VIGUIDataModel *VIGUIObject::GetDataModel() { return model; }
void VIGUIObject::SetSelected(bool on) { selected = on; }
int VIGUIObject::IsSelected() { return selected; }
#ifdef FAYDARK_PC
int VIGUIObject::OnKeyUp(int key) { return 0; }        // the original returns nothing in these two
int VIGUIObject::OnKeyDown(int key) { return 0; }
#else
int VIGUIObject::OnKeyUp(int key) {}        // retail returns nothing in these two
int VIGUIObject::OnKeyDown(int key) {}
#endif
int VIGUIObject::HandleEvent(VIWnd *from, int message, ptrint value, ptrint extra) { return 0; }

void VIGUIPageBuilder::SetCurrentGUIPage(VIGUIPage *newPage) { page = newPage; }
VIGUIPage *VIGUIPageBuilder::GetCurrentGUIPage() { return page; }
VIWndGenericRenderer *VIGUIPageBuilder::GetGenericRenderer() { return renderer; }
void VIGUIPageBuilder::SetCurrentGUIObject(VIGUIObject *newObject) { object = newObject; }
VIGUIObject *VIGUIPageBuilder::GetCurrentGUIObject() { return object; }

const char *VIGUIPage::GetName() { return name; }
void VIGUIPage::SetSelectorX(short newX) { selectorX = newX; }
void VIGUIPage::SetSelectorY(short newY) { selectorY = newY; }
