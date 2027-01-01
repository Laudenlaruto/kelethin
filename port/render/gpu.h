// The port's renderer: takes the triangles that the game's lists come to (port/graphics without its pixels) and draws them with the graphics card, through SDL's GPU interface: Metal, Vulkan
// or Direct3D 12. How many pixels it draws is free; the game thinks of 1280 x 448, of which every two side by side are one on the screen.
#pragma once
#include "../graphics/frame.h"

#include <memory>
#include <string>
#include <vector>

struct SDL_Window;
struct SDL_GPUDevice;

namespace render {

struct Look {                   // how the finished picture is shown, from doSuperSample()
    float red = 1, green = 1, blue = 1;     // 1: as drawn
    float fresh = 1;            // how much of the new picture; the rest is the one before (blur)
};

class Gpu {
public:
    // window may be null: then pictures can only be read back. width and height: of the picture that is drawn
    static std::unique_ptr<Gpu> open(SDL_Window *window, int width, int height, std::string *problem);
    ~Gpu();
    Gpu(const Gpu &) = delete;

    std::function<uint8_t *(uint32_t address)> memory;      // where the game's memory is, by the DMA's addresses
    std::function<bool(const uint8_t *texture)> unwritten;  // what does not go into Choice::written; may be empty
    void sent(int channel, uint32_t address, int quadwords);
    void draw(const std::vector<ps2::Record> &records, const uint8_t *vuMemory, uint16_t place);
    // Draws what has come together since the last time. `time` below 1, with `between` set: everything stands between its place in the picture before (0) and the new one (1).
    void finish(float time = 1);
    // The same picture at another time. This and present() may run in another thread while the game is at the next picture, but not beside finish(), resize() and forget().
    void again(float time);
    bool between = false;
    uint32_t changingFrom = 0, changingTo = 0;              // where the game writes its packets anew for every picture
    bool present(const Look &look);                         // shows it in the window; false: there is no window to draw into now
    std::vector<uint8_t> screen(int width, int height);     // what present() showed last, as a screen of that size has it
    std::vector<uint8_t> picture();                         // RGBA of what finish() left, width x height
    // While the game loads, its loading screen shows pictures whose memory has been given back already: on the PS2 they are still in the chip. With this set the renderer only shows what it
    // knows, and does not look into the game's memory for textures.
    bool resident = false;
    void resize(int width, int height);
    void forget();                                          // all textures: another level comes

    // What a player can choose; shadows count from the next resize() or refresh() on, textures from the next forget() on
    struct Choice {
        bool smooth = false;                                // the interface's textures, too, are mixed between their pixels
        bool fineShadows = true;
        bool smoothEdges = true;                            // of what is drawn: four measuring points in every pixel; like the shadows from the next refresh() on
        std::string textures;                               // folder with the player's own, named like those in `written`; empty: none
        bool waits = false;                                 // for the player's own textures, in tests: else the game's are shown until they are read
        std::string written;                                // folder that the game's textures are written to, for whoever wants to make others
    } choice;
    // The night of the start screen over the finished picture: another sky, moonlight, mist by depth, light that spreads. Places are parts of the picture, 0 to 1, from the upper left corner.
    // finish() takes it over, for its picture and the ones in between. While it is on, present() does not look at the game's colours and blur; picture() stays the game's. What it is made of
    // can be tuned in night.h.
    struct Night {
        bool on = false;
        float time = 0;                                     // seconds
        float town = 0;                                     // 0: only sky and mist (nothing is loaded yet), 1: the game's picture stands in it; between: it comes out of the mist
        float calm = 1;                                     // how dark the left side is, where the menu is written
        struct Light { float x = 0, y = 0, strength = 0; bool lamp = false; } lights[16];      // torches, and lamp: paper lanterns
        int count = 0;
        float glowX = 0, glowY = 0, glow = 0;               // the light beside the chosen line of the menu
    } night;
    void refresh();                                         // the same size again, with new choices
    // Something that lies over the shown picture (RGBA with transparency), in the middle; empty: nothing
    void overlay(const std::vector<uint8_t> &pixels, int width, int height);
    void corner(const std::vector<uint8_t> &pixels, int width, int height);         // the same in the lower left corner, as large as it is, over everything
    // Small square pictures over that, the buttons of a touch screen: handed over once, and then only told which of them is where
    struct Sprite { int picture; float x, y, size; };        // its middle and how wide it is, in pixels of the window
    std::vector<Sprite> sprites;
    void spritePictures(const std::vector<std::vector<uint8_t>> &pixels, int size);
    double waited = 0;                                      // seconds that finish() and present() have spent waiting for the graphics card or the display

    int width() const;
    int height() const;
    struct Counts { long triangles = 0, draws = 0, textures = 0, uploaded = 0; double followed = 0; long absent = 0; } counts;        // absent: triangles left out because their texture is not there yet        // of the last finish()

private:
    Gpu();
    struct Inside;
    std::unique_ptr<Inside> in;
};
}  // namespace render
