// VIUI: what draws the user interface: its texts, its textures and its sounds, by number.
#ifndef VIUI_H
#define VIUI_H

// Retail copies a VIVect2I with a constructor of its own, and such a class is passed by reference to a copy: every function that
// takes a VIVect2I by value needs it.
#if defined(VIMATH_H) && !defined(VIVECT2I_COPY) && !defined(VIVECT2I_COPY_SET)
#error "include viui.h before vimath.h, or define VIVECT2I_COPY"
#endif
#if !defined(VIVECT2I_COPY) && !defined(VIVECT2I_COPY_SET)
#define VIVECT2I_COPY
#endif
#include "vimath.h"
#include "vicolor.h"
#include "viblendmode.h"
#include "vifont.h"
#include "vistringtable.h"

class VIRaster;
class VIDictionary;
class VISoundDevice;

enum VIUISoundId { VIUISOUND_0, VIUISOUND_BACK = 8, VIUISOUND_NO = 9, VIUISOUND_KEY = 11, VIUISOUND_OK = 13, VIUISOUND_ALERT = 15 };
enum VIUITexId { VIUITEX_0, VIUITEX_TICKD = 87, VIUITEX_TICKR = 89, VIUITEX_TICKU = 90 };
enum VIUIIconName { VIUIICON_TILE = 1 };        // the name is a guess: a row of data\textures.txt

struct VIUISound {
    int unknown0;
    float volume;               // 0x04
};

struct VIUITexture {
    VIUITexId id;               // 0x00
    VIUIIconName name;          // 0x04
    VIVect2I at;                // 0x08
    VIVect2I size;              // 0x10
    VIAlphaBlendMode mode;      // 0x18
    float alpha;                // 0x1C
    unsigned int flags;         // 0x20
};

// the eight textures of a frame, each with its flags
struct VIUIFrameParam {
    struct Part {
        VIUITexId texture;
        unsigned int flags;
    };

    Part leftTop, top, rightTop, right, rightBottom, bottom, leftBottom, left;
};

VIUISound *GetUISound(VIUISoundId id);
VIUITexture *GetUITexture(VIUITexId id);

class VIUI {
public:
    VIUI();
    ~VIUI();
    int Init(VIRaster *raster, VISoundDevice *sound, VIDictionary *dictionary);
    void Close();
    int ReloadWords();
    void SetLanguage(int language);
    void Begin2D();
    void End2D();
    int SoundPlay(VIUISoundId sound);
    int SoundPlay(const char *name, float volume);

    int Blit(int name, VIVect2I at, VIAlphaBlendMode mode, float alpha, unsigned int flags);
    int Blit(int name, VIVect2I at, VIVect2I from, VIVect2I size, VIAlphaBlendMode mode, float alpha, unsigned int flags);
    int Blit(VIUITexId texture, VIVect2I at);
    int Blit(VIUITexId texture, VIVect2I at, VIVect2I size);
    int BlitEx(VIUITexId texture, VIVect2I at, VIAlphaBlendMode mode, float alpha, unsigned int flags);
    int BlitEx(VIUITexId texture, VIVect2I at, VIVect2I size, VIAlphaBlendMode mode, float alpha, unsigned int flags);
    int StretchBlitEx(VIUITexId texture, VIVect2I at, VIVect2I size, VIAlphaBlendMode mode, float alpha);
    int BlitRect(VIUITexId texture, VIVect2I at, VIVect2I size, VIAlphaBlendMode mode, float alpha);
    int BlitHorz(VIVect2I at, VIUITexId texture, int width, VIAlphaBlendMode mode, float alpha, unsigned int flags);
    int BlitVert(VIVect2I at, VIUITexId texture, int height, VIAlphaBlendMode mode, float alpha, unsigned int flags);
    int BlitStuddedHorz(VIVect2I at, VIUITexId bar, VIUITexId stud, int width, int studs, VIAlphaBlendMode mode, float alpha, unsigned int flags);
    int BlitFrame(VIVect2I at, VIVect2I size, VIUIFrameParam frame, VIAlphaBlendMode mode, float alpha, unsigned char left);
    int BlitStuddedFrame(VIVect2I at, VIVect2I size, VIUIFrameParam frame, VIUIFrameParam studs, int columns, int rows,
                         VIAlphaBlendMode mode, float alpha, unsigned char left);
    int BlitFillFrame(VIVect2I at, VIVect2I size, VIUIFrameParam frame, VIUITexId fill, VIAlphaBlendMode mode, float alpha,
                      unsigned char left);
    int BlitFillStuddedFrame(VIVect2I at, VIVect2I size, VIUIFrameParam frame, VIUIFrameParam studs, VIUITexId fill, int columns, int rows,
                             VIAlphaBlendMode mode, float alpha, unsigned char left);
    int BlitBar(const char *text, VIColor32F color, VIVect2I at, VIUITexId ends, VIUITexId middle, int width,
                VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow);
    int BlitBar(const unsigned short *text, VIColor32F color, VIVect2I at, VIUITexId ends, VIUITexId middle, int width,
                VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow);
    int BlitBar(unsigned short text, VIColor32F color, VIVect2I at, VIUITexId ends, VIUITexId middle, int width,
                VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow);
    int BlitBar(const char *text, VIColor32F color, VIVect2I at, VIUITexId left, VIUITexId right, VIUITexId middle, int width,
                VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow);
    int BlitBar(const unsigned short *text, VIColor32F color, VIVect2I at, VIUITexId left, VIUITexId right, VIUITexId middle, int width,
                VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow);
    int BlitBar(unsigned short text, VIColor32F color, VIVect2I at, VIUITexId left, VIUITexId right, VIUITexId middle, int width,
                VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow);
    int BlitVertBar(VIVect2I at, VIUITexId top, VIUITexId bottom, VIUITexId middle, int height, VIAlphaBlendMode mode, float alpha);
    int BlitAbilityIcon(VIVect2I at, int active, VIAlphaBlendMode mode, float alpha);
    void FillRectangle(const VIVect2I *corners, const VIColor32F *color);
    void FrameRectangle(const VIVect2I *corners, const VIColor32F *color, int width);
    void FrameFillRectangle(const VIVect2I *corners);

    // the texts that are an unsigned short are rows of the table of texts
    int DrawStringEx(const char *text, int x, int y, VIColor32F color, int shadow);
    int DrawStringEx(const unsigned short *text, int x, int y, VIColor32F color, int shadow);
    int DrawStringEx(unsigned short text, int x, int y, VIColor32F color, int shadow);
    int DrawCenteredStringEx(const char *text, int x, int y, VIColor32F color, unsigned int width, int shadow);
    int DrawCenteredStringEx(const unsigned short *text, int x, int y, VIColor32F color, unsigned int width, int shadow);
    int DrawCenteredStringEx(unsigned short text, int x, int y, VIColor32F color, unsigned int width, int shadow);

    // Inline functions of ours (the game has no copy of them): the string in the player's language, and the font with the raster and the
    // dictionary filled in.
    const unsigned short *GetString(int row) { return strings.GetString(row, language); }
    int TextWidth(const char *text) { return font.GetStringWidth(raster, dictionary, text); }
    int TextWidth(const unsigned short *text) { return font.GetStringWidth(raster, dictionary, text); }
    int TextHeight() { return font.GetHeight(raster, dictionary); }
    void Print(int x, int y, const unsigned short *text) { font.DrawString(raster, dictionary, text, x, y); }
    void PrintCentered(int x, int y, const unsigned short *text, unsigned int width) { font.DrawCenteredString(raster, dictionary, text, x, y, width); }
    void PrintCentered(const char *text, int x, int y, unsigned int width) { font.DrawCenteredString(raster, dictionary, text, x, y, width); }

    VIStringTable strings;      // 0x00: data\words.txt, one column per language
    VIStringTable textures;     // 0x10: data\textures.txt
    VIStringTable sounds;       // 0x20: data\UISound.txt
    int language;               // 0x30: the column of strings
    int unknown34;              // set to 0 when the words are read
    VIFont font;                // 0x38
    VIRaster *raster;           // 0x48
    VISoundDevice *soundDevice; // 0x4C
    VIDictionary *dictionary;   // 0x50
};

#endif
