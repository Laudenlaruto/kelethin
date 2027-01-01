// VIRaster: the renderer (srs/VIRaster*). The complete class. What it hands out has headers of its own, and a file includes those that
// it needs: vimaterial.h, visurface.h, viprimbuffer.h (with VIColorBuffer), virfont.h.
// viraster.h has the methods that retail expands in some places.
#ifndef VIRASTER_CLASS_H
#define VIRASTER_CLASS_H

#pragma interface

#include "../ptrint.h"
#include "vimath.h"
#include "vicolor.h"
#include "vicontainers.h"
#include "virastertess.h"
#include "viraster_types.h"

class VIColorBuffer;
class VIDictionary;
class VIMaterial;
class VIMaterialPal;
class VIPickSegment;
class VIPrimBuffer;
class VIRFont;
class VISurface;
struct VIBillboard;
struct VIPrimVertexPackVUNCG;
struct sceGsDBuffDc;            // gsdbuffer.h

struct VIRasterDirLight {
    VIVect3 direction;          // 0x00
    VIColor32F color;           // 0x0C
};

struct VIRasterPointLight {
    VIVect3 location;           // 0x00
    float range;                // 0x0C
    VIColor32F color;           // 0x10
};

// The packet of a material that was used lately.
struct VIRasterMaterialLRU {
    VIQWord *packet;            // 0x00
    int size;                   // 0x04: quadwords
    ptrint material;            // 0x08: -1 for none
    int frame;                  // 0x0C: VIRaster::flushes when it was used last
};

class VIRaster {
public:
    VIRaster();
    ~VIRaster();
    int Init(void *memory);
    int Init(void *memory, int newWidth, int newHeight, int newKeepsPicture);
    int Init();
    int Reset();
    int Close();
    int Clear();
    int SetScreenResolution(int width, int height);

    // a picture
    int BeginScene();
    int EndScene();
    int Flush();
    int Flip();
    int ReleaseDeferred();
    void SetClipAndLight(int mode);
    int SetClearColor(const VIColor32F &color);
    const VIColor32F &GetClearColor() const;
    int SetTime(long time);
    long GetTime();
    int NumTextureSwaps();
    int DebugResources();
    int DebugEEMicro();

    // the lists for the graphics chip
    int InitSPRDoubleBuffer();
    int SwapSPRBuffer();
    int SPRBuffer();
    int InitDMADoubleBuffer();
    int ClearDMADoubleBuffer();
    int FlushDMABufferIfFull();
    static int InitDMACHandler();
    int RemoveDMACHandler();
    int InitGSRegisters(_sceDmaTag **tag);
    long GetZBufferReg() const;
    int SetGSScissoring();
    int SetGSDithering(int on);
    int SetGSDitherMatrix(int kind, _sceDmaTag **tag);
    int UploadRasterMicro(_sceDmaTag **tag);
    int UploadBillboardMicro(_sceDmaTag **tag);
    int UploadMatrices(_sceDmaTag **tag);
    int UploadPreTrans(_sceDmaTag **tag);
    int UploadPerMaterial(_sceDmaTag **tag);

    // matrices
    const VIMatrix44 &GetModelView() const;
    int SetModelView(const VIMatrix44 &m);
    const VIMatrix44 &GetProjection() const;
    int SetProjection(const VIMatrix44 &m);
    void Frustum(VIMatrix44 &m, float left, float right, float top, float bottom, float near, float far);
    void Orthographic(VIMatrix44 &m, float left, float right, float top, float bottom, float near, float far);
    int SetPreTranslations(int count, VIVect3 *translations, const VIVect3 &origin);
    int SetObjectBlends(int count, VIMatrix44 *blends);
    int Viewport(int left, int top, int right, int bottom);
    int GetViewport(int &left, int &top, int &right, int &bottom) const;
    int CalcMatrices();
    int CalcClipToScreen();
    void SetZBias(int bias);
    int Begin2D();
    int End2D();
    int Store2D();
    int Restore2D();

    // lights and fog
    int SetDefaultLights(const VIMatrix44 &matrix);
    int SetAmbient(const VIColor32F &color);
    int SetSunLight(const VIMatrix44 &matrix, const VIRasterDirLight &light);
    int SetDirLight(int index, const VIMatrix44 &matrix, const VIRasterDirLight &light);
    int SetPointLight(int index, const VIMatrix44 &matrix, const VIRasterPointLight &light);
    int EnableAmbient(int enable);
    int EnableSunLight(int enable);
    int EnableDirLight(int i, int enable);
    int EnableAllDirLights(int enable);
    int EnablePointLight(int i, int enable);
    int EnableAllPointLights(int enable);
    int EnableAllLights(int enable);
    int MaxDirLights();
    int MaxPointLights();
    int SetStaticLighting(const VIColor32F &color);
    const VIColor32F &GetStaticLighting() const;
    int SetFog(int mode, float start, float end, const VIColor32F &color);
    int SetFogRegisters();

    // vertices one at a time
    int BeginTriStrip();
    int EndTriStrip();
    int BeginTriFan();
    int EndTriFan();
    int BeginLines();
    int EndLines();
    int UV(const VIVect2 &uv);
    int Normal(const VIVect3 &normal);
    int Color(const VIColor32F &color);
    int Vertex(const VIVect2 &at);
    int Vertex(const VIVect2I &at);
    int Vertex(const VIVect3 &at);
    int Vertex(int x, int y, float z);      // no symbol, as BlitVertex(): retail expands them in the one file that has them
    void BlitVertex(int i, const VIVect2I &at, const VIVect3 &normal, const VIColor32F &color);
    int DrawBBox(const VIBBox &box, const VIColor32F &color);
    int BeginBillboards(VIBillboard **billboards, int count);
    int EndBillboards();

    // pictures and text on the screen
    int BlitBegin(_sceDmaTag **tag);
    int BlitEnd(_sceDmaTag **tag);
    int Blit(int surface, unsigned int flags, const VIVect2I &at, VIAlphaBlendMode mode, float alpha);
    int Blit(int surface, unsigned int flags, const VIVect2I &at, const VIVect2I &from, const VIVect2I &size, VIAlphaBlendMode mode, float alpha);
    int StretchBlit(int surface, unsigned int flags, const VIVect2I &at, const VIVect2I &toSize, const VIVect2I &from, const VIVect2I &size, VIAlphaBlendMode mode, float alpha);
    int DrawString(int font, const VIVect2I &at, const VIColor32F &color, const char *text);
    int DrawString(int font, const VIVect2I &at, const VIColor32F &color, const unsigned short *text);
    int DrawCenteredString(int font, const VIVect2I &at, const VIColor32F &color, const char *text, unsigned int width);
    int DrawCenteredString(int font, const VIVect2I &at, const VIColor32F &color, const unsigned short *text, unsigned int width);
    int DrawCenteredString(int font, const VIVect3 &at, const VIColor32F &color, const char *text);
    int CalcCenteredStringScreenRect(int font, const VIVect3 &at, const char *text, VIRect &rect);

    // buffers of vertices
    int CreatePrimBuffer(int hold);
    VIPrimBuffer *PrimBuffer(int index);
    int SharePrimBuffer(int index);
    int ReleasePrimBuffer(int index, VIDictionary &dictionary);
    int CreateColorBuffer(int hold);
    VIColorBuffer *ColorBuffer(int index);
    int ShareColorBuffer(int index);
    int ReleaseColorBuffer(int index, VIDictionary &dictionary);
    int DrawPrimBuffer(int index, int palette, unsigned int flags);
    int DrawPrimBuffer(int index, int colors, int palette, unsigned int flags);
    int DrawPrimBuffer(int index, int palette, float blend, unsigned int flags);
    int DrawPrimBufferVUNC(int index, int palette, unsigned int flags);
    int DrawPrimBufferPackVUNC(int index, int palette, unsigned int flags);
    int DrawPrimBufferPackVUNC(int index, int colors, int palette, unsigned int flags);
    int DrawPrimBufferPackVUNCG(int index, int palette, unsigned int flags);
    int DrawPrimBufferTessPackVUNCG(int index, int palette, unsigned int flags);
    int DrawPrimBufferPackVUNBW(int index, int palette, unsigned int flags);
    int DrawPrimBufferPackVU(int index, int palette, float blend, unsigned int flags);
    void EnableTessellation(int on);
    int TessTriangle(VIVect3 &a, VIVect3 &b, VIVect3 &c, VIPrimVertexPackVUNCG *va, VIPrimVertexPackVUNCG *vb, VIPrimVertexPackVUNCG *vc);

    // which triangle a line hits
    int PickPrimBuffer(VIPickSegment &segment, int buffer, int palette);
    int PickPrimBuffer(VIPickSegment &segment, int buffer, int colors, int palette);
    int PickPrimBufferVUNC(VIPickSegment &segment, VIPrimBuffer &buffer, VIMaterialPal &palette);
    int PickPrimBufferPackVUNC(VIPickSegment &segment, VIPrimBuffer &buffer, VIMaterialPal &palette);
    int PickPrimBufferPackVUNC(VIPickSegment &segment, VIPrimBuffer &buffer, VIColorBuffer &colors, VIMaterialPal &palette);
    int PickPrimBufferPackVUNCG(VIPickSegment &segment, VIPrimBuffer &buffer, VIMaterialPal &palette);
    int PickPrimBufferPackVUNBW(VIPickSegment &segment, VIPrimBuffer &buffer, VIMaterialPal &palette);
    int Pick(VIPickSegment &segment, ptrint material, VIVect3 &a, VIVect3 &b, VIVect3 &c);
    int CalcHitColor(VIPickSegment &segment, VIVect3 &a, VIVect3 &b, VIVect3 &c, VIColor32 &colorA, VIColor32 &colorB, VIColor32 &colorC);
    int PointInTriangle(VIVect3 &point, VIPlane &plane, VIVect3 &a, VIVect3 &b, VIVect3 &c);
    int Cull(VIPickSegment &segment, VISphere &sphere);
    int Cull(VIPickSegment &segment, VIBBox &box);

    // surfaces, materials, lists of materials and fonts
    int CreateSurface(int hold);
    VISurface *Surface(int index);
    int ShareSurface(int index);
    int ReleaseSurface(int index, VIDictionary &dictionary);
    ptrint CreateMaterial(int hold);
    ptrint CopyMaterial(ptrint from, int hold);
    VIMaterial *Material(ptrint index);
    int ShareMaterial(ptrint index);
    int ReleaseMaterial(ptrint index, VIDictionary &dictionary);
    int MaterialHasDepthSort(ptrint material);
    int AddMaterial(ptrint material, _sceDmaTag **tag);
    int SetMaterial(ptrint material);
    int InitMaterialLRU(int count);
    int ClearMaterialLRU();
    int CreateDefaultResources();
    int SetSolidFillMaterial();
    int SetSolidFillUIMaterial();
    int SetSolidFillUIAVGMaterial();
    int SetWireframeMaterial();
    int SetPortalMaterial();
    int SetOverrideMaterial();
    int SetWireframe(int enable);
    int SetSolidFill(int enable);
    int SetMultiTexture(int enable);
    int CreateMaterialPal(int count, int hold);
    int CopyMaterialPal(int from, int hold);
    VIMaterialPal *MaterialPal(int index);
    int ShareMaterialPal(int index);
    int ReleaseMaterialPal(int index, VIDictionary &dictionary);
    int GetMaterialPalSize(int palette);
    VIMaterial *GetMaterialPalEntry(int palette, ptrint i);
    int MaterialPalHasDepthSort(int palette);
    int CreateFont(int hold);
    VIRFont *Font(int index);
    int ShareFont(int index);
    int ReleaseFont(int index, VIDictionary &dictionary);
    int GetPointSize(int font);
    int GetWidth(int font, char c);
    int GetWidth(int font, unsigned short c);
    int GetStringWidth(int font, const char *text);
    int GetStringWidth(int font, const unsigned short *text);

    static sceGsDBuffDc DBuffer;
    // places in the memory of the vector unit
    static int ColorMatrix;
    static int PrimBuffer1;
    static int PrimBuffer2;
    static int ObjectBlendsBuffer;
    static int PreTransBuffer;
    static int RenderFlags;
    // and the entries of its program
    static int RInitOffset;
    static int RMaterialOffset;
    static int RStripOffset;
    static int RStrip2Offset;
    static int RStrip3Offset;
    static int RStrip4Offset;
    static int RStrip5Offset;
    static int RStrip6Offset;
    static int RFanOffset;

    int spr;                                    // 0x0000: the half of the scratchpad in use
    int spr0;                                   // 0x0004
    int spr1;                                   // 0x0008
    VIVect2 uv;                                 // 0x000C: of the next vertex, as the next two
    VIVect3 normal;                             // 0x0014
    VIColor32F color;                           // 0x0020
    int vertexCount;                            // 0x0030
    VIQWord *vertex;                            // 0x0034: the next word
    VIQWord *first;                             // 0x0038: the first word
    int tessellate;                             // 0x003C
    VIRasterTess tess;                          // 0x0040
    float zBias;                                // 0x4488
    int fogMode;                                // 0x448C
    float fogStart;                             // 0x4490
    float fogEnd;                               // 0x4494
    VIColor32F fogColor;                        // 0x4498
    VIMatrix44 storedModelView __attribute__((aligned(16)));    // 0x44B0: these four by Store2D()
    VIMatrix44 storedProjection;                // 0x44F0
    unsigned char storedAmbientOn;              // 0x4530
    unsigned char storedSunOn;                  // 0x4531
    int viewX;                                  // 0x4534
    int viewY;                                  // 0x4538
    int viewWidth;                              // 0x453C
    int viewHeight;                             // 0x4540
    float middleX;                              // 0x4544: of the view
    float middleY;                              // 0x4548
    float scaleX;                               // 0x454C: 1 / middle
    float scaleY;                               // 0x4550
    int width;                                  // 0x4554: of the picture
    int height;                                 // 0x4558
    float halfWidth;                            // 0x455C
    float halfHeight;                           // 0x4560
    float inverseHalfWidth;                     // 0x4564
    float inverseHalfHeight;                    // 0x4568
    float nearZ;                                // 0x456C: what the depth buffer holds for the nearest and the farthest
    float farZ;                                 // 0x4570
    float offsetX;                              // 0x4574: of the middle of the view, in the 4096 points of the chip
    float offsetY;                              // 0x4578
    VIColor32F clearColor;                      // 0x457C
    int overridden;                             // 0x458C: all is drawn with the one material
    int wireframe;                              // 0x4590
    int solidFill;                              // 0x4594
    int multiTexture;                           // 0x4598: whether a material may have more than one layer
    int ditherMatrix;                           // 0x459C
    ptrint material;                            // 0x45A0
    ptrint solidFillMaterial;                   // 0x45A4
    ptrint solidFillUIMaterial;                 // 0x45A8
    ptrint solidFillUIAVGMaterial;              // 0x45AC
    ptrint wireframeMaterial;                   // 0x45B0
    ptrint portalMaterial;                      // 0x45B4
    ptrint blitMaterial;                        // 0x45B8
    int blitSurface;                            // 0x45BC: -1 for none
    int blitMode;                               // 0x45C0
    int billboards;                             // 0x45C4
    int pointLit;                               // 0x45C8
    int unknown45CC;
    long time;                                  // 0x45D0
    int frame;                                  // 0x45D8
    int building;                               // 0x45DC: 1 a strip, 2 a fan or blits
    int lightsDirty;                            // 0x45E0
    int matrixDirty;                            // 0x45E4
    int preTranslated;                          // 0x45E8
    int letters[256];                           // 0x45EC: of the text that is drawn
    VIVect3 origin;                             // 0x49EC
    VIVect3 translations[32];                   // 0x49F8: of the vertex groups
    VIPool<VIPrimBuffer *> primBuffers;         // 0x4B78
    VIList<VIPrimBuffer *> releasedPrimBuffers; // 0x4B90
    VIPool<VIColorBuffer *> colorBuffers;       // 0x4B9C
    VIPool<VISurface *> surfaces;               // 0x4BB4
    VIList<VISurface *> releasedSurfaces;       // 0x4BCC
    VIList<VIMaterial> materials;               // 0x4BD8
    VIPool<VIMaterialPal *> materialPals;       // 0x4BE4
    VIPool<VIRasterMaterialLRU> recentMaterials;        // 0x4BFC
    char *packets;                              // 0x4C14: of the recent materials
    int materialCount;                          // 0x4C18: different ones since the last flush
    _sceDmaTag *dmaBuffers[2];                  // 0x4C1C
    _sceDmaTag *dmaTag;                         // 0x4C24
    _sceDmaTag *dmaStart;                       // 0x4C28
    int flushes;                                // 0x4C2C
    int flushState;                             // 0x4C30
    VIPool<VIRFont *> fonts;                    // 0x4C34
    VIMicroProgram microcode;                   // 0x4C4C: which is loaded
    unsigned char keepsPicture;                 // 0x4C50: until the first BeginScene()
};

#endif
