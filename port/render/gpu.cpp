#include "gpu.h"
#include "night.h"
#include "programs.h"
#include "shaders_metal.h"
#include "shaders_spirv.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace render {
namespace {
unsigned field(uint64_t v, int at, int bits) { return unsigned(v >> at & ((1ull << bits) - 1)); }
template <class T> T get(const uint8_t *p) { T v; memcpy(&v, p, sizeof v); return v; }
template <class T> void put(uint8_t *p, T v) { memcpy(p, &v, sizeof v); }

struct Point { float x, y, z; uint8_t color[4]; float s, t, q, before[3], stqBefore[3]; };      // before: in the picture before
// The shaders read these as they are; fours of floats lie the same way in all their languages
struct State { float source[4], target[4], texture[4], alpha[4], region[4]; };

uint64_t hash(const uint8_t *p, size_t n, uint64_t h)
{
    for (; n >= 8; p += 8, n -= 8)
        h = (h ^ get<uint64_t>(p)) * 0x9E3779B97F4A7C15ull, h ^= h >> 29;
    return h;
}
enum { MAIN = -1, NONE = -2, SHADOW = -3, COPY = -4 };          // in place of a texture's number: what is drawn into
}

// Reads the player's own textures beside the game: they are large, and the game does not wait for them
struct Loader {
    struct Job { uint64_t name; std::string file; };
    struct Done { uint64_t name = 0; int w = 0, h = 0; std::vector<uint8_t> pixels; };
    std::mutex mutex;
    std::condition_variable woken, ready;
    std::deque<Job> jobs;
    std::deque<Done> done;
    std::vector<std::thread> threads;
    size_t working = 0;
    bool ends = false;
    std::string folder;
    std::unordered_set<std::string> there;                      // its files, as they were when it was looked at first

    std::string has(const std::string &in, const char *file)    // the whole name, when there is such a file
    {
        if (in != folder) {
            folder = in, there.clear();
            int n = 0;
            if (char **all = SDL_GlobDirectory(in.c_str(), "*.png", 0, &n)) {
                there.insert(all, all + n);
                SDL_free(all);
            }
        }
        return there.count(file) ? in + "/" + file : std::string();
    }
    void want(uint64_t name, const std::string &file)
    {
        if (threads.empty())
            for (int i = 0; i < 3; i++)
                threads.emplace_back([this] { work(); });
        const std::lock_guard l(mutex);
        jobs.push_back({name, file}), woken.notify_one();
    }
    void work()
    {
        std::unique_lock l(mutex);
        while (true) {
            // not more than can be taken soon: each is some megabytes
            woken.wait(l, [this] { return ends || (!jobs.empty() && done.size() < 32); });
            if (ends)
                return;
            const Job j = std::move(jobs.front());
            jobs.pop_front(), working++;
            l.unlock();
            Done d;
            d.name = j.name;
            SDL_Surface *s = SDL_LoadPNG(j.file.c_str()), *c = s ? SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32) : nullptr;
            if (c && c->w <= 8192 && c->h <= 8192) {
                d.w = c->w, d.h = c->h, d.pixels.resize(size_t(c->w) * size_t(c->h) * 4);
                for (int y = 0; y < c->h; y++)
                    memcpy(&d.pixels[size_t(y) * size_t(c->w) * 4], (const uint8_t *)c->pixels + y * c->pitch, size_t(c->w) * 4);
            }
            SDL_DestroySurface(c), SDL_DestroySurface(s);
            l.lock();
            working--, done.push_back(std::move(d)), ready.notify_one();
        }
    }
    bool next(Done &d, bool waits)
    {
        std::unique_lock l(mutex);
        if (waits)
            ready.wait(l, [this] { return !done.empty() || (jobs.empty() && !working); });
        if (done.empty())
            return false;
        d = std::move(done.front()), done.pop_front(), woken.notify_one();
        return true;
    }
    void drop()                                                 // nobody needs them any more
    {
        const std::lock_guard l(mutex);
        jobs.clear(), done.clear(), woken.notify_all();
    }
    ~Loader()
    {
        {
            const std::lock_guard l(mutex);
            ends = true, woken.notify_all();
        }
        for (auto &t : threads)
            t.join();
    }
};

struct Gpu::Inside {
    Loader loader;
    void ownOnes();
    SDL_GPUDevice *device = nullptr;
    SDL_Window *window = nullptr;
    bool metal = false;
    SDL_GPUTextureFormat deep = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;    // of the depths
    int width = 0, height = 0;
    float view = 1280, side = 0;                                // how much the picture shows of what the game draws, in its units, and how much of that is left of its own picture
    SDL_GPUTexture *color = nullptr, *depth = nullptr, *shadowDepth = nullptr, *last = nullptr, *white = nullptr;
    SDL_GPUTexture *fine = nullptr, *fineDepth = nullptr;       // the picture with four measuring points in every pixel, when edges are smooth; `color` is made from it
    bool canBeFine = false;
    std::vector<SDL_GPUTexture *> copies;                       // pieces of the picture (heat, distortion): a fire has nine, and those that follow each other are made together, for the same reason
    std::vector<SDL_GPUTexture *> shadows;                      // one for each that a picture has: all are drawn before the picture itself, which a change of target in the middle would slow down
    int shadowSize = 0, copyWide = 0, copyHigh = 0;
    SDL_GPUSampler *samplers[2][2] = {}, *slanted[2] = {};      // linear, repeating; for the player's own textures, which have smaller ones of themselves: sharp on slanted ground, too
    SDL_GPUGraphicsPipeline *pipelines[3][2][3][2] = {};        // one measuring point, four, four and the texture at each of them; subtracting; depth: always, greater or equal, greater; writing depth
    SDL_GPUGraphicsPipeline *show = nullptr, *blur = nullptr;
    NightPainter painter;                                       // for Gpu::night
    Night night;                                                // as it was at the last finish()
    float at = 1;                                               // between the last two pictures of the game: what is in `color`
    bool between = false;
    SDL_GPUBuffer *points = nullptr, *indices = nullptr;
    SDL_GPUTransferBuffer *staging = nullptr;
    size_t room = 0;

    // the lists of the game, down to triangles
    ps2::Gs gs;
    ps2::Vu1 vu;
    ps2::Chain chain{gs, vu};
    ps2::Gs reader;                                             // the game's textures are packets for the chip, too: this one only reads them
    ps2::Vu1 noVu;
    ps2::Chain reading{reader, noVu};
    uint16_t place = 0;
    uint32_t texture = 0;                                       // of the record that is drawn now: the game's _texture
    int textureNumber = NONE;
    bool woven = false;                                         // its upper half are the even lines and its lower half the odd ones (drawTexture in src/main/cacheclear.cpp)

    struct Step {                                               // some triangles in one state, or a copy of a part of the picture
        int target, picture, pipeline, sampler;
        State state;
        uint32_t first, count;
        SDL_GPUTexture *bound;                                  // its texture, once the picture is complete
        bool own;                                               // which is one of the player's
        int shadow;                                             // which of the shadows or copies it makes or shows
        int copy[4];                                            // x, y, width, height; of triangles: the rectangle they are cut to
    };
    std::vector<Point> vertices;
    std::vector<uint32_t> order;
    std::vector<Step> steps, drawn;                             // drawn: of the last finish(), for again()
    // For pictures in between: what one run of a program draws, to be found again in the next picture
    struct Piece { uint64_t name; uint32_t first, count; bool world; };      // world: from a program; what the lists draw themselves is flat (the interface), and many parts of it look alike
    std::vector<Piece> pieces, piecesBefore;
    std::vector<Point> verticesBefore;
    uint64_t recordName = 0;
    uint32_t runs = 0;
    void piece(bool world)
    {
        if (!pieces.empty())
            pieces.back().count = uint32_t(vertices.size()) - pieces.back().first;
        pieces.push_back({recordName * 0x9E3779B97F4A7C15ull + runs++, uint32_t(vertices.size()), 0, world});
    }
    long followed = 0, absent = 0;
    void findBefore();
    void encode(SDL_GPUCommandBuffer *c, float time);
    void through(SDL_GPUCommandBuffer *c, SDL_GPUTexture *to, SDL_GPUTexture *from, SDL_GPUGraphicsPipeline *with, SDL_GPULoadOp load, const float (&look)[8], const SDL_GPUViewport *where = nullptr);
    void toScreen(SDL_GPUCommandBuffer *c, SDL_GPUTexture *screen, float w, float h);
    std::vector<uint8_t> read(SDL_GPUTexture *what, int w, int h);
    ps2::Vertex before[2];                                      // the last triangle's last two corners, for strips
    bool strip = false;

    struct Picture { SDL_GPUTexture *texture; int width, height; bool repeat; long used; bool own; };
    std::vector<Picture> pictures;
    std::vector<int> free;
    std::unordered_map<uint64_t, int> known;                    // by what a texture is made of
    std::map<int, uint64_t> names;
    std::unordered_map<uint64_t, int> lastKnown;                // by where the pixels were and how large they are
    const bool *resident = nullptr;
    const Choice *choice = nullptr;
    const std::function<bool(const uint8_t *)> *unwritten = nullptr;
    SDL_GPUGraphicsPipeline *lay = nullptr;                     // puts the overlay on the screen
    SDL_GPUTexture *over = nullptr;
    int overWidth = 0, overHeight = 0;
    SDL_GPUTexture *corner = nullptr;
    std::vector<SDL_GPUTexture *> spriteTextures;
    const std::vector<Sprite> *sprites = nullptr;
    int cornerWidth = 0, cornerHeight = 0;
    std::unordered_map<uint32_t, int> thisFrame;                // the game's textures that were looked up already
    struct New { int picture; std::vector<uint8_t> pixels; };
    std::vector<New> fresh;
    long frame = 0;
    uint64_t uploads = 1;                                       // counts what was sent to the chip's memory directly

    bool wasNight = false;                                      // the last shown picture was the start screen's: the game's first one is not mixed with it
    std::vector<std::pair<SDL_GPUTexture *, long>> gone;        // forgotten at that picture, released one later
    bool forgets = false;                                       // forget() was called while a picture was made
    SDL_GPUFence *sent[2] = {};                                 // the last two pictures on their way to the card
    std::vector<uint64_t> lastKey;                              // the registers that the last step was made from
    uint64_t keyChanges = 0, keyTexture = 0;                    // gs.changes and the texture when it was last compared
    int lastStep = -1;

    void primitive(const ps2::Vertex *v, int count);
    int pictureFor(uint64_t tex0, uint64_t texa);
    int add(uint64_t name, std::vector<uint8_t> pixels, int w, int h, bool repeat);
    SDL_GPUTexture *make(SDL_GPUTextureFormat format, SDL_GPUTextureUsageFlags usage, int w, int h, SDL_GPUSampleCount points = SDL_GPU_SAMPLECOUNT_1);
    bool targets();
    SDL_GPUTexture *textureOf(int n) const { return n >= 0 ? pictures[size_t(n)].texture : white; }
    bool oneMore(std::vector<SDL_GPUTexture *> &list, int w, int h);
};

Gpu::Gpu() : in(new Inside) {}
int Gpu::width() const { return in->width; }
int Gpu::height() const { return in->height; }

SDL_GPUTexture *Gpu::Inside::make(SDL_GPUTextureFormat format, SDL_GPUTextureUsageFlags usage, int w, int h, SDL_GPUSampleCount points)
{
    SDL_GPUTextureCreateInfo info = {};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = format;
    info.usage = usage;
    info.width = Uint32(w), info.height = Uint32(h);
    info.layer_count_or_depth = info.num_levels = 1;
    info.sample_count = points;
    return SDL_CreateGPUTexture(device, &info);
}

bool Gpu::Inside::targets()
{
    for (auto *list : {&shadows, &copies})
      for (SDL_GPUTexture *t : *list)
        SDL_ReleaseGPUTexture(device, t);
    shadows.clear(), copies.clear();
    for (SDL_GPUTexture **t : {&color, &depth, &shadowDepth, &last, &fine, &fineDepth}) {
        if (*t)
            SDL_ReleaseGPUTexture(device, *t);
        *t = nullptr;
    }
    const SDL_GPUTextureUsageFlags both = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    const SDL_GPUTextureFormat rgba = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, z = deep;
    shadowSize = choice->fineShadows ? std::clamp(128 * (height / 448), 128, 1024) : 128;
    view = std::max(1280.0f, 960.0f * float(width) / float(height)), side = (view - 1280) / 2;
    color = make(rgba, both, width, height);
    depth = make(z, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER, width, height);      // (the night looks at it)
    shadowDepth = make(z, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET, shadowSize, shadowSize);
    copyWide = std::max(1, int(128 * float(width) / view)), copyHigh = std::max(1, 128 * height / 448);
    last = make(rgba, both, width, height);
    if (!color || !depth || !shadowDepth || !last || !oneMore(shadows, shadowSize, shadowSize) || !oneMore(copies, copyWide, copyHigh))
        return false;
    if (choice->smoothEdges && canBeFine) {
        fine = make(rgba, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, width, height, SDL_GPU_SAMPLECOUNT_4);
        fineDepth = make(z, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET, width, height, SDL_GPU_SAMPLECOUNT_4);
        if (!fine || !fineDepth) {                              // no room: then without
            for (SDL_GPUTexture **t : {&fine, &fineDepth}) {
                if (*t)
                    SDL_ReleaseGPUTexture(device, *t);
                *t = nullptr;
            }
        }
    }
    SDL_GPUCommandBuffer *c = SDL_AcquireGPUCommandBuffer(device);
    for (SDL_GPUTexture *t : {color, last, fine}) {
        if (!t)
            continue;
        SDL_GPUColorTargetInfo info = {};
        info.texture = t;
        info.load_op = SDL_GPU_LOADOP_CLEAR;
        info.store_op = SDL_GPU_STOREOP_STORE;
        SDL_EndGPURenderPass(SDL_BeginGPURenderPass(c, &info, 1, nullptr));
    }
    for (SDL_GPUTexture *t : {depth, shadowDepth, fineDepth}) {
        if (!t)
            continue;
        SDL_GPUDepthStencilTargetInfo info = {};
        info.texture = t;
        info.load_op = SDL_GPU_LOADOP_CLEAR;
        info.store_op = SDL_GPU_STOREOP_STORE;
        SDL_EndGPURenderPass(SDL_BeginGPURenderPass(c, nullptr, 0, &info));
    }
    return SDL_SubmitGPUCommandBuffer(c);
}

// Another one, empty
bool Gpu::Inside::oneMore(std::vector<SDL_GPUTexture *> &list, int w, int h)
{
    SDL_GPUTexture *t = make(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER, w, h);
    if (!t)
        return false;
    SDL_GPUCommandBuffer *c = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUColorTargetInfo info = {};
    info.texture = t, info.load_op = SDL_GPU_LOADOP_CLEAR, info.store_op = SDL_GPU_STOREOP_STORE;
    SDL_EndGPURenderPass(SDL_BeginGPURenderPass(c, &info, 1, nullptr));
    SDL_SubmitGPUCommandBuffer(c);
    list.push_back(t);
    return true;
}

std::unique_ptr<Gpu> Gpu::open(SDL_Window *window, int width, int height, std::string *problem)
{
    std::unique_ptr<Gpu> gpu(new Gpu);
    Inside &i = *gpu->in;
    auto failed = [&](const char *what) {
        if (problem)
            *problem = std::string(what) + ": " + SDL_GetError();
        return nullptr;
    };
    // what a phone's may not have, and nothing here needs
    const SDL_PropertiesID p = SDL_CreateProperties();
    SDL_SetBooleanProperty(p, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_MSL_BOOLEAN, true), SDL_SetBooleanProperty(p, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_SPIRV_BOOLEAN, true);
    SDL_SetBooleanProperty(p, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN, getenv("GPU_DEBUG") != nullptr);
    for (const char *f : {SDL_PROP_GPU_DEVICE_CREATE_FEATURE_CLIP_DISTANCE_BOOLEAN, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_DEPTH_CLAMPING_BOOLEAN, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_INDIRECT_DRAW_FIRST_INSTANCE_BOOLEAN})
        SDL_SetBooleanProperty(p, f, false);
    i.device = SDL_CreateGPUDeviceWithProperties(p);
    SDL_DestroyProperties(p);
    if (!i.device)
        return failed("no graphics device");
    if (window && !SDL_ClaimWindowForGPUDevice(i.device, window))
        return failed("the window cannot be drawn into");
    i.window = window;
    i.sprites = &gpu->sprites, i.choice = &gpu->choice, i.unwritten = &gpu->unwritten;
    i.width = width, i.height = height;

    // every shader in the languages that there are; the first that the device takes is used
    struct Code { SDL_GPUShaderFormat format; const void *code; size_t size; const char *entry; };
    const SDL_GPUShaderFormat takes = SDL_GetGPUShaderFormats(i.device);
    i.metal = takes & SDL_GPU_SHADERFORMAT_MSL;
    // With vsync Vulkan may let the game wait for as long as the window's picture is not taken. It keeps its own time anyway, so the newest picture at every turn of the screen is enough
    if (window && !i.metal && SDL_WindowSupportsGPUPresentMode(i.device, window, SDL_GPU_PRESENTMODE_MAILBOX))
        SDL_SetGPUSwapchainParameters(i.device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_MAILBOX);
    // one of the two is there on every device
    if (!SDL_GPUTextureSupportsFormat(i.device, i.deep, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER))
        i.deep = SDL_GPU_TEXTUREFORMAT_D24_UNORM;
    i.canBeFine = SDL_GPUTextureSupportsSampleCount(i.device, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, SDL_GPU_SAMPLECOUNT_4) && SDL_GPUTextureSupportsSampleCount(i.device, i.deep, SDL_GPU_SAMPLECOUNT_4);
    auto shader = [&](SDL_GPUShaderStage stage, Uint32 samplers, std::initializer_list<Code> codes) -> SDL_GPUShader * {
        for (const Code &c : codes) {
            if (!(takes & c.format))
                continue;
            SDL_GPUShaderCreateInfo info = {};
            info.code = (const Uint8 *)c.code;
            info.code_size = c.size;
            info.entrypoint = c.entry;
            info.format = c.format;
            info.stage = stage;
            info.num_samplers = samplers;
            info.num_uniform_buffers = 1;
            return SDL_CreateGPUShader(i.device, &info);
        }
        SDL_SetError("none for this device");
        return nullptr;
    };
    const SDL_GPUShaderFormat metal = SDL_GPU_SHADERFORMAT_MSL, spirv = SDL_GPU_SHADERFORMAT_SPIRV;
    const size_t draw = strlen(DRAW_METAL), showing = strlen(SHOW_METAL);
    SDL_GPUShader *dv = shader(SDL_GPU_SHADERSTAGE_VERTEX, 0, {{metal, DRAW_METAL, draw, "drawVertex"}, {spirv, DRAW_VERT_SPIRV, sizeof DRAW_VERT_SPIRV, "main"}}),
                  *df = shader(SDL_GPU_SHADERSTAGE_FRAGMENT, 1, {{metal, DRAW_METAL, draw, "drawFragment"}, {spirv, DRAW_FRAG_SPIRV, sizeof DRAW_FRAG_SPIRV, "main"}}),
                  *de = shader(SDL_GPU_SHADERSTAGE_FRAGMENT, 1, {{metal, DRAW_METAL, draw, "drawEachFragment"}, {spirv, DRAW_EACH_FRAG_SPIRV, sizeof DRAW_EACH_FRAG_SPIRV, "main"}}),
                  *sv = shader(SDL_GPU_SHADERSTAGE_VERTEX, 0, {{metal, SHOW_METAL, showing, "showVertex"}, {spirv, SHOW_VERT_SPIRV, sizeof SHOW_VERT_SPIRV, "main"}}),
                  *sf = shader(SDL_GPU_SHADERSTAGE_FRAGMENT, 1, {{metal, SHOW_METAL, showing, "showFragment"}, {spirv, SHOW_FRAG_SPIRV, sizeof SHOW_FRAG_SPIRV, "main"}});
    if (!dv || !df || !de || !sv || !sf)
        return failed("a shader");
    SDL_GPUVertexBufferDescription buffer = {0, sizeof(Point), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
    SDL_GPUVertexAttribute attributes[5] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 0}, {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, 12}, {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 16},
                                            {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 28}, {4, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 40}};
    for (int way = 0; way < (i.canBeFine ? 3 : 1); way++)
      for (int subtracts = 0; subtracts < 2; subtracts++)
        for (int test = 0; test < 3; test++)
            for (int writes = 0; writes < 2; writes++) {
                SDL_GPUColorTargetDescription target = {};
                target.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
                target.blend_state.enable_blend = true;         // the shader has multiplied the colour already, and its alpha is the factor for what is there
                target.blend_state.src_color_blendfactor = target.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
                target.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
                target.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
                target.blend_state.color_blend_op = subtracts ? SDL_GPU_BLENDOP_REVERSE_SUBTRACT : SDL_GPU_BLENDOP_ADD;
                target.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
                SDL_GPUGraphicsPipelineCreateInfo info = {};
                info.vertex_shader = dv, info.fragment_shader = way == 2 ? de : df;
                info.multisample_state.sample_count = way ? SDL_GPU_SAMPLECOUNT_4 : SDL_GPU_SAMPLECOUNT_1;
                info.vertex_input_state = {&buffer, 1, attributes, 5};
                info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
                info.rasterizer_state.enable_depth_clip = true;
                info.depth_stencil_state.enable_depth_test = true;
                info.depth_stencil_state.enable_depth_write = writes;
                info.depth_stencil_state.compare_op = test == 0 ? SDL_GPU_COMPAREOP_ALWAYS : test == 1 ? SDL_GPU_COMPAREOP_GREATER_OR_EQUAL : SDL_GPU_COMPAREOP_GREATER;
                info.target_info.color_target_descriptions = &target;
                info.target_info.num_color_targets = 1;
                info.target_info.depth_stencil_format = i.deep;
                info.target_info.has_depth_stencil_target = true;
                if (!(i.pipelines[way][subtracts][test][writes] = SDL_CreateGPUGraphicsPipeline(i.device, &info)))
                    return failed("a pipeline");
            }
    for (int k = 0; k < 3; k++) {
        if (k != 1 && !window)
            continue;
        SDL_GPUColorTargetDescription target = {};
        target.format = k == 1 ? SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM : SDL_GetGPUSwapchainTextureFormat(i.device, window);
        target.blend_state.enable_blend = k;
        target.blend_state.color_blend_op = target.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        target.blend_state.src_color_blendfactor = target.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        target.blend_state.dst_color_blendfactor = target.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        SDL_GPUGraphicsPipelineCreateInfo info = {};
        info.vertex_shader = sv, info.fragment_shader = sf;
        info.rasterizer_state.enable_depth_clip = true;
        info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP;
        info.target_info.color_target_descriptions = &target;
        info.target_info.num_color_targets = 1;
        if (!((k == 2 ? i.lay : k ? i.blur : i.show) = SDL_CreateGPUGraphicsPipeline(i.device, &info)))
            return failed("the pipeline that shows the picture");
    }
    for (SDL_GPUShader *s : {dv, df, de, sv, sf})
        SDL_ReleaseGPUShader(i.device, s);
    for (int linear = 0; linear < 2; linear++)
        for (int repeats = 0; repeats < 2; repeats++) {
            SDL_GPUSamplerCreateInfo info = {};
            info.min_filter = info.mag_filter = linear ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
            info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR, info.max_lod = 16;
            info.address_mode_u = info.address_mode_v = info.address_mode_w = repeats ? SDL_GPU_SAMPLERADDRESSMODE_REPEAT : SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
            i.samplers[linear][repeats] = SDL_CreateGPUSampler(i.device, &info);
            if (linear)
                info.enable_anisotropy = true, info.max_anisotropy = 8, i.slanted[repeats] = SDL_CreateGPUSampler(i.device, &info);
        }
    i.white = i.make(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, SDL_GPU_TEXTUREUSAGE_SAMPLER, 1, 1);
    if (!i.targets())
        return failed("the pictures to draw into");

    i.gs.draws = false;
    i.gs.primitive = [&i](const ps2::Vertex *v, int n) { i.primitive(v, n); };
    i.gs.copied = [&i](const int *c) {
        Inside::Step s = {};
        s.target = COPY, s.picture = NONE;
        memcpy(s.copy, c, sizeof s.copy);
        i.steps.push_back(s), i.lastStep = -1;
    };
    i.chain.native = program;
    i.chain.memory = i.reading.memory = [g = gpu.get()](uint32_t a) { return g->memory(a); };
    i.reader.draws = false;
    i.resident = &gpu->resident;
    i.vu.kick = [&i](uint32_t address) {
        i.piece(true);
        if (address <= 1024 - 260) {
            i.gs.gif(i.vu.data + address * 16, 1024 - address);
            return;
        }
        std::vector<uint8_t> twice(i.vu.data, i.vu.data + sizeof i.vu.data);
        twice.insert(twice.end(), i.vu.data, i.vu.data + sizeof i.vu.data);
        i.gs.gif(&twice[address % 1024 * 16], 1024);
    };
    return gpu;
}

Gpu::~Gpu()
{
    if (!in->device)
        return;
    SDL_WaitForGPUIdle(in->device);
    in->steps.clear(), in->fresh.clear();
    forget();
    for (auto &g : in->gone)
        SDL_ReleaseGPUTexture(in->device, g.first);
    for (SDL_GPUFence *f : in->sent)
        if (f)
            SDL_ReleaseGPUFence(in->device, f);
    in->painter.end();
    for (auto *list : {&in->shadows, &in->copies, &in->spriteTextures})
      for (SDL_GPUTexture *t : *list)
        SDL_ReleaseGPUTexture(in->device, t);
    for (SDL_GPUTexture *t : {in->color, in->depth, in->shadowDepth, in->last, in->white, in->over, in->corner, in->fine, in->fineDepth})
        if (t)
            SDL_ReleaseGPUTexture(in->device, t);
    for (auto &way : in->pipelines)
        for (auto &a : way)
            for (auto &b : a)
                for (SDL_GPUGraphicsPipeline *p : b)
                    if (p)
                        SDL_ReleaseGPUGraphicsPipeline(in->device, p);
    for (SDL_GPUGraphicsPipeline *p : {in->show, in->blur, in->lay})
        if (p)
            SDL_ReleaseGPUGraphicsPipeline(in->device, p);
    for (auto &a : in->samplers)
        for (SDL_GPUSampler *s : a)
            if (s)
                SDL_ReleaseGPUSampler(in->device, s);
    for (SDL_GPUSampler *s : in->slanted)
        if (s)
            SDL_ReleaseGPUSampler(in->device, s);
    for (SDL_GPUBuffer *b : {in->points, in->indices})
        if (b)
            SDL_ReleaseGPUBuffer(in->device, b);
    if (in->staging)
        SDL_ReleaseGPUTransferBuffer(in->device, in->staging);
    if (in->window)
        SDL_ReleaseWindowFromGPUDevice(in->device, in->window);
    SDL_DestroyGPUDevice(in->device);
}

void Gpu::resize(int width, int height)
{
    if (width == in->width && height == in->height)
        return;
    in->width = width, in->height = height;
    refresh();
}
void Gpu::refresh()
{
    SDL_WaitForGPUIdle(in->device);
    in->targets();
    in->drawn.clear();                                      // they name the old ones
}

// Pixels into a texture at once, for the few that do not come with a picture
static void upload(SDL_GPUDevice *device, SDL_GPUTexture *to, const uint8_t *pixels, int width, int height, bool smaller)
{
    SDL_GPUTransferBufferCreateInfo info = {SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, Uint32(width * height * 4), 0};
    SDL_GPUTransferBuffer *buffer = SDL_CreateGPUTransferBuffer(device, &info);
    memcpy(SDL_MapGPUTransferBuffer(device, buffer, false), pixels, info.size);
    SDL_UnmapGPUTransferBuffer(device, buffer);
    SDL_GPUCommandBuffer *c = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUCopyPass *pass = SDL_BeginGPUCopyPass(c);
    SDL_GPUTextureTransferInfo from = {buffer, 0, Uint32(width), Uint32(height)};
    SDL_GPUTextureRegion region = {};
    region.texture = to, region.w = Uint32(width), region.h = Uint32(height), region.d = 1;
    SDL_UploadToGPUTexture(pass, &from, &region, false);
    SDL_EndGPUCopyPass(pass);
    if (smaller)
        SDL_GenerateMipmapsForGPUTexture(c, to);
    SDL_SubmitGPUCommandBuffer(c);
    SDL_ReleaseGPUTransferBuffer(device, buffer);
}

void Gpu::overlay(const std::vector<uint8_t> &pixels, int width, int height)
{
    if (in->over)
        SDL_ReleaseGPUTexture(in->device, in->over), in->over = nullptr;
    if (pixels.empty())
        return;
    in->over = in->make(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, SDL_GPU_TEXTUREUSAGE_SAMPLER, width, height);
    in->overWidth = width, in->overHeight = height;
    upload(in->device, in->over, pixels.data(), width, height, false);
}

void Gpu::corner(const std::vector<uint8_t> &pixels, int width, int height)
{
    if (in->corner)
        SDL_ReleaseGPUTexture(in->device, in->corner), in->corner = nullptr;
    if (pixels.empty())
        return;
    in->corner = in->make(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, SDL_GPU_TEXTUREUSAGE_SAMPLER, width, height);
    in->cornerWidth = width, in->cornerHeight = height;
    if (in->corner)
        upload(in->device, in->corner, pixels.data(), width, height, false);
}

void Gpu::spritePictures(const std::vector<std::vector<uint8_t>> &pixels, int size)
{
    for (SDL_GPUTexture *t : in->spriteTextures)
        SDL_ReleaseGPUTexture(in->device, t);
    in->spriteTextures.clear();
    for (const std::vector<uint8_t> &p : pixels) {
        in->spriteTextures.push_back(in->make(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, SDL_GPU_TEXTUREUSAGE_SAMPLER, size, size));
        if (in->spriteTextures.back())
            upload(in->device, in->spriteTextures.back(), p.data(), size, size, false);
    }
}

void Gpu::forget()
{
    if (!in->steps.empty() || !in->fresh.empty()) {       // a picture is being made that names them: when it is done
        in->forgets = true;
        return;
    }
    in->forgets = false;
    in->loader.drop(), in->loader.folder.clear();                // and the folder is looked at again
    for (Inside::Picture &p : in->pictures)
        if (p.texture)
            in->gone.push_back({p.texture, in->frame});      // again() may still show them
    in->pictures.clear(), in->free.clear(), in->known.clear(), in->names.clear(), in->fresh.clear(), in->thisFrame.clear(), in->lastKnown.clear();
    in->lastStep = -1, in->lastKey.clear();
}

// ---------------------------------------------------------------- textures
int Gpu::Inside::add(uint64_t name, std::vector<uint8_t> pixels, int w, int h, bool repeat)
{
    SDL_GPUTexture *t = nullptr;
    std::string better;                                         // the player's own in its place
    if (w > 0 && h > 0 && (!choice->textures.empty() || !choice->written.empty())) {
        // its name for people: size and contents, the same in every game
        char file[64];
        snprintf(file, sizeof file, "/%dx%d-%016llx.png", w, h, (unsigned long long)hash(pixels.data(), pixels.size(), uint64_t(w) << 32 | uint64_t(h)));
        if (!choice->textures.empty())
            better = loader.has(choice->textures, file + 1);
        if (!choice->written.empty() && !(*unwritten && texture && (*unwritten)(chain.memory(texture))) && !SDL_GetPathInfo((choice->written + file).c_str(), nullptr)) {
            SDL_Surface *out = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, pixels.data(), w * 4);
            SDL_SavePNG(out, (choice->written + file).c_str());
            SDL_DestroySurface(out);
        }
    }
    if (!t && w > 0 && h > 0)
        t = make(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, SDL_GPU_TEXTUREUSAGE_SAMPLER, w, h);
    if (!t)
        return NONE;
    int n;
    if (free.empty())
        n = int(pictures.size()), pictures.push_back({});
    else
        n = free.back(), free.pop_back();
    pictures[size_t(n)] = {t, w, h, repeat, frame, false};
    known[name] = n, names[n] = name;
    fresh.push_back({n, std::move(pixels)});
    if (!better.empty())
        loader.want(name, better);
    return n;
}

// Those that have been read since the last picture take the place of the game's, which are shown until then
void Gpu::Inside::ownOnes()
{
    size_t bytes = 0;
    Loader::Done d;
    while (bytes < (choice->waits ? SIZE_MAX : size_t(24) << 20) && loader.next(d, choice->waits)) {
        const auto k = known.find(d.name);
        if (k == known.end() || d.pixels.empty())               // forgotten meanwhile, or not a picture
            continue;
        Picture &p = pictures[size_t(k->second)];
        SDL_GPUTextureCreateInfo info = {};
        info.type = SDL_GPU_TEXTURETYPE_2D, info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
        info.width = Uint32(d.w), info.height = Uint32(d.h), info.layer_count_or_depth = 1;
        info.num_levels = 1 + Uint32(std::log2(std::max(d.w, d.h)));
        SDL_GPUTexture *t = SDL_CreateGPUTexture(device, &info);
        if (!t)
            continue;
        upload(device, t, d.pixels.data(), d.w, d.h, info.num_levels > 1);
        gone.push_back({p.texture, frame});                     // the last picture may still be shown again
        p.texture = t, p.own = true;
        bytes += d.pixels.size();
    }
}

int Gpu::Inside::pictureFor(uint64_t tex0, uint64_t texa)
{
    const uint32_t at = field(tex0, 0, 14);
    if (texture && at == place)
        return COPY;
    if (texture && at == ((place + 31u) & ~31u))
        return SHADOW;
    if (texture && at == place + 4u) {
        if (textureNumber != NONE)
            return textureNumber;
        if (auto k = thisFrame.find(texture | woven); k != thisFrame.end())
            return textureNumber = k->second;
        const uint8_t *t = chain.memory(texture);
        const uint16_t w = get<uint16_t>(t), h = get<uint16_t>(t + 2), kind = get<uint16_t>(t + 8);
        const uint32_t data = get<uint32_t>(t + 20), table = get<uint32_t>(t + 16);
        const uint64_t where = uint64_t(data ? data : table) << 32 | uint32_t(w) << 16 | h | uint64_t(woven) << 15;
        if (*resident) {
            auto k = lastKnown.find(where);
            const bool there = k != lastKnown.end() && k->second < int(pictures.size()) && pictures[size_t(k->second)].texture;
            if (there)
                pictures[size_t(k->second)].used = frame;
            return textureNumber = there ? k->second : NONE;
        }
        // what it is made of: the palette and a sample of the pixels
        uint64_t name = hash(t, 16, uint64_t(texture) << 1 | 1) ^ (woven ? 0x5851F42D4C957F2Dull : 0);
        if (data) {
            uint32_t tag = data;
            for (int n = 0; n < 1280; n++) {
                const uint8_t *p = chain.memory(tag);
                const uint32_t w0 = get<uint32_t>(p), size = std::min((w0 & 0xFFFF) * 16, 0xFF0u);
                if (n)
                    for (uint32_t k = 16; k + 16 <= size; k += 256)
                        name = hash(p + k, 16, name);
                else {
                    name = hash(p + 0x30, 0x450, name);         // behind the first address, up to the second: the palette
                    for (uint32_t k = 0x490; k + 16 <= size; k += 64)
                        name = hash(p + k, 16, name);
                }
                if ((w0 >> 28 & 7) == 6)
                    break;
                tag = get<uint32_t>(p + 4);
            }
        } else if (table && !(kind & 1)) {
            const uint8_t *p = chain.memory(table);
            const size_t size = size_t(get<uint16_t>(t + 6)) * 16, second = kind & 4 ? 0x470 : 0xB0;
            name = hash(p + 0x20, second - 0x20, name);
            for (size_t k = second + 16; k + 16 <= size; k += size > 8192 ? 240 : 16)
                name = hash(p + k, 16, name);
        } else
            return textureNumber = NONE;
        auto k = known.find(name);
        if (k != known.end()) {
            pictures[size_t(k->second)].used = frame;
            lastKnown[where] = k->second;
            return textureNumber = thisFrame[texture | woven] = k->second;
        }
        // What a texture does not fill would show the one before it: nobody sees that, but its name (add()) would be another one every time
        const size_t end = std::min(reader.memory.size(), size_t(4) << 20), from = std::min(end, size_t(place) * 256);       // (nothing is put before its place)
        std::fill(reader.memory.begin() + long(from), reader.memory.begin() + long(end), uint8_t(0));
        if (data) {                                             // through the chip's memory, which knows how to read it
            uint8_t *p = const_cast<uint8_t *>(chain.memory(data));
            const uint16_t a = get<uint16_t>(p + 0x24), b = get<uint16_t>(p + 0x484);     // the places in the chip; put back, the memory is the game's
            put<uint16_t>(p + 0x24, place), put<uint16_t>(p + 0x484, uint16_t(place + 4));
            reading.gifChain(data);
            put(p + 0x24, a), put(p + 0x484, b);
        } else {
            const uint8_t *p = chain.memory(table);
            const size_t size = size_t(get<uint16_t>(t + 6)) * 16, second = kind & 4 ? 0x474 : kind & 0x2000 ? 0xB4 : 0;
            std::vector<uint8_t> packet(p, p + size);
            if (size >= 0x16)
                put<uint16_t>(&packet[0x14], place);
            if (second && size >= second + 2)
                put<uint16_t>(&packet[second], uint16_t(place + 4));
            reading.gifData(packet.data(), size / 16);
        }
        reader.write(0x06, tex0);                               // loads the palette
        int width = 0, height = 0;
        const std::vector<uint8_t> all = reader.texture(tex0, texa, width, height, w, h);      // (the game calls most of them 1024 by 1024)
        const int sw = std::min<int>(w, width), sh = std::min<int>(h, height);
        std::vector<uint8_t> pixels(size_t(sw) * size_t(sh) * 4);
        for (int y = 0; y < sh; y++)
            memcpy(&pixels[size_t(y * sw) * 4], &all[size_t(woven && sh % 2 == 0 ? y / 2 + y % 2 * (sh / 2) : y) * size_t(sw) * 4], size_t(sw) * 4);
        return textureNumber = thisFrame[texture | woven] = lastKnown[where] = add(name, std::move(pixels), sw, sh, sw == width && sh == height);
    }
    // something that lies in the chip's memory for longer: the reflections, the shadow's blob
    const uint64_t name = hash((const uint8_t *)&tex0, 8, uploads * 2);
    auto k = known.find(name);
    if (k != known.end()) {
        pictures[size_t(k->second)].used = frame;
        return k->second;
    }
    int width = 0, height = 0;
    std::vector<uint8_t> all = gs.texture(tex0, texa, width, height);
    return add(name, std::move(all), width, height, true);
}

// ---------------------------------------------------------------- triangles
void Gpu::Inside::primitive(const ps2::Vertex *v, int count)
{
    const uint64_t *r = gs.reg, mode = (r[0] & 7) | ((r[0x1A] & 1 ? r[0] : r[0x1B]) & 0x7F8);
    const size_t c = field(mode, 9, 1);
    const int type = int(mode & 7);
    if (const bool w = (r[0x22] & 3) == 1; w != woven)
        woven = w, textureNumber = NONE;
    const bool same = lastStep >= 0 && gs.changes == keyChanges && texture == keyTexture && uint64_t(textureNumber) == lastKey[10];
    const uint64_t key[] = {uint64_t(woven), mode & 0x3F8, r[0x42 + c], r[0x47 + c], r[0x4C + c], r[0x4E + c], mode & 16 ? r[0x06 + c] : 0, r[0x08 + c], r[0x14 + c], texture, uint64_t(textureNumber), r[0x40 + c]};
    if (!same && (lastStep < 0 || lastKey.size() != std::size(key) || memcmp(key, lastKey.data(), sizeof key))) {
        Step s = {};
        const unsigned page = field(r[0x4C + c], 0, 9);
        s.target = page == 0 ? MAIN : texture && page == ((place + 31u) & ~31u) >> 5 ? SHADOW : NONE;
        const uint64_t blend = r[0x42 + c], test = r[0x47 + c], cut = r[0x40 + c];
        s.copy[0] = int(field(cut, 0, 11)), s.copy[1] = int(field(cut, 32, 11));
        s.copy[2] = int(field(cut, 16, 11)) + 1 - s.copy[0], s.copy[3] = int(field(cut, 48, 11)) + 1 - s.copy[1];
        float ones = 1, alphas = 0, thereOnes = 0, thereAlphas = 0;
        bool subtracts = false;
        if (mode & 64) {                                        // (A - B) * C + D
            const unsigned A = field(blend, 0, 2), B = field(blend, 2, 2), C = field(blend, 4, 2), D = field(blend, 6, 2);
            const float fix = float(field(blend, 32, 8)) / 128;
            const float mine = float(A == 0) - float(B == 0), there = float(A == 1) - float(B == 1);
            ones = float(D == 0) + (C == 2 ? mine * fix : C == 1 ? mine : 0), alphas = C == 0 ? mine : 0;
            thereOnes = float(D == 1) + (C == 2 ? there * fix : C == 1 ? there : 0), thereAlphas = C == 0 ? there : 0;
            if (ones <= 0 && alphas <= 0 && (ones < 0 || alphas < 0))
                subtracts = true, ones = -ones, alphas = -alphas;
        }
        s.state.source[0] = ones, s.state.source[1] = alphas, s.state.target[0] = thereOnes, s.state.target[1] = thereAlphas;
        s.picture = NONE;
        bool repeats = false;
        if (mode & 16) {
            const uint64_t tex0 = r[0x06 + c], clamp = r[0x08 + c];
            s.picture = pictureFor(tex0, r[0x3B]);
            float w = 128, h = 128;
            if (s.picture >= 0)
                w = float(pictures[size_t(s.picture)].width), h = float(pictures[size_t(s.picture)].height), repeats = pictures[size_t(s.picture)].repeat;
            if (s.picture == NONE) {                            // not there: nothing is drawn
                lastStep = -1;
                absent++;
                return;
            }
            s.state.texture[0] = 1 / w, s.state.texture[1] = 1 / h, s.state.texture[2] = 1, s.state.texture[3] = field(tex0, 35, 2) >= 2 ? 1.0f : 0.0f;
            s.state.alpha[0] = float(field(tex0, 34, 1));
            if (field(clamp, 0, 2) == 2) {                      // half a texel inside, so that the filter does not reach beyond
                s.state.region[0] = (float(field(clamp, 4, 10)) + 0.5f) / w, s.state.region[2] = (float(field(clamp, 14, 10)) + 0.5f) / w;
                s.state.region[1] = (float(field(clamp, 24, 10)) + 0.5f) / h, s.state.region[3] = (float(field(clamp, 34, 10)) + 0.5f) / h;
            }
        }
        const unsigned alpha = field(test, 0, 1) ? field(test, 1, 3) : 1, fails = field(test, 12, 2);
        bool writes = !field(r[0x4E + c], 32, 1);
        if (alpha == 0 && fails == 1)
            writes = false;                                     // "never", and then the colour alone
        else if (alpha == 2 || alpha == 6)
            s.state.alpha[1] = alpha == 2 ? 1 : 2, s.state.alpha[2] = float(field(test, 4, 8));
        const unsigned z = field(test, 17, 2);
        s.pipeline = (subtracts ? 6 : 0) + (z == 2 ? 2 : z == 3 ? 4 : 0) + writes;
        s.sampler = int(field(r[0x14 + c], 5, 1)) * 2 + repeats;
        s.first = uint32_t(order.size());
        steps.push_back(s);
        lastStep = int(steps.size()) - 1;
        lastKey.assign(key, key + std::size(key));
        lastKey[10] = uint64_t(textureNumber);                   // it may just have been looked up
        strip = false;
    }
    keyChanges = gs.changes, keyTexture = texture;
    Step &s = steps[size_t(lastStep)];
    if (s.target == NONE)
        return;
    const bool fst = mode & 256;
    const float width = fst ? 1 : float(1 << field(r[0x06 + c], 26, 4)), height = fst ? 1 : float(1 << field(r[0x06 + c], 30, 4));
    auto point = [&](const ps2::Vertex &p) {
        Point o = {p.x, p.y, float(std::min(p.z, 65535u)) / 65536, {p.r, p.g, p.b, p.a}, p.s * width, p.t * height, p.q == 0 ? 1e-9f : p.q, {}, {}};
        memcpy(o.before, &o.x, 12), memcpy(o.stqBefore, &o.s, 12);
        vertices.push_back(o);
        return uint32_t(vertices.size() - 1);
    };
    if (count == 3) {
        const uint32_t n = uint32_t(vertices.size());
        if (type == 4 && strip && !memcmp(before, v, sizeof before)) {
            point(v[2]);
            order.push_back(n - 2), order.push_back(n - 1), order.push_back(n);
        } else {
            point(v[0]), point(v[1]), point(v[2]);
            order.insert(order.end(), {n, n + 1, n + 2});
        }
        if (type == 4)
            memcpy(before, v + 1, sizeof before), strip = true;
        s.count += 3;
        return;
    }
    strip = false;
    ps2::Vertex a = v[0], b = v[count - 1];
    if (type == 6) {                                            // a rectangle: everything but place and texture from the second corner
        a.z = b.z, a.r = b.r, a.g = b.g, a.b = b.b, a.a = b.a, a.q = b.q;
        // The PS2 looks at the corner of its coarse pixels and this at the middle of fine ones: back by the difference, and the texture with it, so that pieces side by side touch
        // (and nothing is left at the edge of a shadow's square, where it would stay for ever: black lines on the ground)
        if (b.x != a.x && b.y != a.y) {
            const bool main = s.target == MAIN;
            const float dx = std::max(0.0f, 0.5f - 0.5f * (main ? view / float(this->width) : 128 / float(shadowSize))), dy = std::max(0.0f, 0.5f - 0.5f * (main ? 448 / float(this->height) : 128 / float(shadowSize)));
            const float ds = (b.s - a.s) / (b.x - a.x) * dx, dt = (b.t - a.t) / (b.y - a.y) * dy;
            for (ps2::Vertex *p : {&a, &b})
                p->x -= dx, p->y -= dy, p->s -= ds, p->t -= dt;
        }
        if (side > 0 && s.target == MAIN && !(mode & 16)) {     // an even colour up to the edge: the wider picture's edge
            for (ps2::Vertex *p : {&a, &b})
                p->x = p->x <= 0.5f ? -side - 4 : p->x >= 1278.5f ? 1284 + side : p->x;
        }
        ps2::Vertex x = b, y = a;
        x.y = a.y, x.t = a.t, y.y = b.y, y.t = b.t;
        const uint32_t n = point(a);
        point(x), point(y), point(b);
        order.insert(order.end(), {n, n + 1, n + 2, n + 2, n + 1, n + 3});
    } else {                                                    // a line, or a point: as thick as a pixel of the PS2
        float dx = b.x - a.x, dy = b.y - a.y;
        const float length = std::max(std::sqrt(dx * dx + dy * dy), 1e-3f);
        dx = type ? dx / length * 0.5f : 0.5f, dy = type ? dy / length * 0.5f : 0.5f;
        ps2::Vertex q[4] = {a, a, b, b};
        const float side[2] = {-dy, dx};
        for (int k = 0; k < 4; k++)
            q[k].x += (k & 1 ? 1 : -1) * side[0] * (type ? 1 : 0) + (type ? 0 : (k & 1 ? 0.5f : -0.5f)), q[k].y += (k & 1 ? 1 : -1) * side[1] * (type ? 1 : 0) + (type ? 0 : (k & 2 ? 0.5f : -0.5f));
        const uint32_t n = point(q[0]);
        point(q[1]), point(q[2]), point(q[3]);
        order.insert(order.end(), {n, n + 1, n + 2, n + 2, n + 1, n + 3});
    }
    s.count += 6;
}

void Gpu::sent(int channel, uint32_t address, int quadwords)
{
    in->texture = 0, in->textureNumber = NONE;
    const long before = in->gs.uploads;
    if (quadwords)
        in->chain.gifData(memory(address), size_t(quadwords));
    else if (channel == 1)
        in->chain.vif1(address);
    else if (channel == 2)
        in->chain.gifChain(address);
    if (in->gs.uploads != before)
        in->uploads++;
}

void Gpu::draw(const std::vector<ps2::Record> &records, const uint8_t *vuMemory, uint16_t place)
{
    Inside &i = *in;
    for (size_t q : {0x3F6u, 0x3FCu, 0x3FDu})                   // see port/graphics/frame.cpp
        memcpy(i.vu.data + q * 16, vuMemory + q * 16, 16);
    memcpy(i.vu.data + 0x3FAC, vuMemory + 0x3FAC, 4);
    memcpy(i.vu.data + 0x3FB4, vuMemory + 0x3FB4, 8);
    i.place = place;
    for (const ps2::Record &r : records) {
        i.texture = r.texture, i.textureNumber = NONE;
        if (between) {                                          // its name: the model and the texture, not the packet, which lies elsewhere every time
            uint64_t name = uint64_t(r.texture) << 8 | uint64_t(r.list) << 4 | (r.flags & 15);
            uint32_t tag = r.tag;
            for (int n = 0; n < 24; n++) {
                const uint8_t *p = memory(tag);
                const uint32_t w0 = get<uint32_t>(p), at = get<uint32_t>(p + 4), id = w0 >> 28 & 7;
                if ((id == 3 || id == 4 || id == 0 || id == 5) && (at < changingFrom || at >= changingTo))
                    name = (name ^ at) * 0xD6E8FEB86659FD93ull, name ^= name >> 32;
                if (id == 0 || id == 6 || id == 7)
                    break;
                tag = id == 1 ? tag + 16 + (w0 & 0xFFFF) * 16 : id == 2 ? at : id == 5 ? tag + 16 + (w0 & 0xFFFF) * 16 : tag + 16;
            }
            i.recordName = name, i.runs = 0;
            i.piece(false);
        }
        if (r.texture) {
            const uint64_t width = get<uint32_t>(memory(r.texture) + 12);
            uint8_t *packet = memory(r.tag);
            uint64_t tex0 = uint64_t(place + 4) | width << 14 | uint64_t(place) << 37 | 1ull << 62;
            if (r.flags & 4) {
                put(packet + 64, get<uint64_t>(packet + 64) | uint64_t(place) << 32);
                tex0 = place | width << 14;
            } else if (r.flags & 0x10) {
                const uint32_t page = ((place + 31u) & ~31u) >> 5;
                put(packet + 64, uint16_t(page));
                tex0 = uint64_t(page) << 5 | width << 14;
            }
            put(packet + 48, tex0);
        }
        i.chain.vif1(r.tag);
    }
    i.texture = 0, i.textureNumber = NONE;
    i.thisFrame.clear();
}

// ---------------------------------------------------------------- to the graphics card
void Gpu::Inside::findBefore()
{
    if (!pieces.empty())
        pieces.back().count = uint32_t(vertices.size()) - pieces.back().first;
    std::unordered_multimap<uint64_t, uint32_t> where;
    where.reserve(piecesBefore.size());
    for (uint32_t n = 0; n < piecesBefore.size(); n++)
        if (piecesBefore[n].count && piecesBefore[n].world)
            where.emplace(piecesBefore[n].name, n);
    for (const Piece &p : pieces) {
        if (!p.count || !p.world)
            continue;
        // the nearest of those that are made alike
        auto [from, to] = where.equal_range(p.name);
        auto best = to;
        float nearest = 1e9f;
        const Point &a = vertices[p.first];
        for (auto k = from; k != to; ++k) {
            const Piece &q = piecesBefore[k->second];
            if (q.count != p.count)
                continue;
            const Point &b = verticesBefore[q.first];
            const float d = std::abs(a.x - b.x) + 2 * std::abs(a.y - b.y);
            if (d < nearest)
                nearest = d, best = k;
        }
        if (best == to)
            continue;
        const Point *b = &verticesBefore[piecesBefore[best->second].first];
        where.erase(best);
        Point *v = &vertices[p.first];
        bool far = false;                                       // a jump, a cut, or something else that looks alike
        for (uint32_t n = 0; n < p.count && !far; n++)
            far = std::abs(v[n].x - b[n].x) > 150 || std::abs(v[n].y - b[n].y) > 75;
        if (far)
            continue;
        followed += p.count;
        for (uint32_t n = 0; n < p.count; n++) {
            memcpy(v[n].before, &b[n].x, 12);
            // a texture that wanders starts again at its beginning at some time
            if (std::abs(v[n].s / v[n].q - b[n].s / b[n].q) < 16 && std::abs(v[n].t / v[n].q - b[n].t / b[n].q) < 16)
                memcpy(v[n].stqBefore, &b[n].s, 12);
        }
    }
}

void Gpu::Inside::encode(SDL_GPUCommandBuffer *c, float time)
{
    SDL_GPURenderPass *pass = nullptr;
    int target = NONE, shadow = 0, pipeline = -1;
    const bool four = fine && !night.on;                        // (the night looks at the depths, which only the plain picture keeps for others)
    for (int shadowsFirst = 1; shadowsFirst >= 0; shadowsFirst--)
      for (const Step &s : drawn) {
        if ((s.target == SHADOW) != bool(shadowsFirst))
            continue;
        if (s.target == COPY) {                                 // a part of the picture becomes a texture, and with the first of a group all of them
            if (s.shadow)
                continue;
            if (pass)
                SDL_EndGPURenderPass(pass), pass = nullptr, target = NONE;
            const float sx = float(width) / view, sy = float(height) / 448;
            for (const Step *k = &s; k != drawn.data() + drawn.size(); k++) {
                if (k->target != COPY)
                    continue;
                if (k != &s && !k->shadow)
                    break;
                SDL_GPUBlitInfo blit = {};
                blit.source.texture = color, blit.source.x = Uint32((float(k->copy[0]) + side) * sx), blit.source.y = Uint32(float(k->copy[1]) * sy);
                blit.source.w = Uint32(std::max(1.0f, float(k->copy[2]) * sx)), blit.source.h = Uint32(std::max(1.0f, float(k->copy[3]) * sy));
                blit.destination.texture = copies[size_t(k->shadow)], blit.destination.w = std::min(blit.source.w, Uint32(copyWide));
                blit.destination.h = std::min(blit.source.h, Uint32(copyHigh));
                blit.source.w = blit.destination.w, blit.source.h = blit.destination.h;
                if (!metal) {                                       // Metal goes on with the picture's last row and column; Vulkan allows nothing that is not in the picture
                    if (blit.source.x >= Uint32(width) || blit.source.y >= Uint32(height))
                        continue;
                    blit.source.w = blit.destination.w = std::min(blit.source.w, Uint32(width) - blit.source.x);
                    blit.source.h = blit.destination.h = std::min(blit.source.h, Uint32(height) - blit.source.y);
                }
                blit.load_op = SDL_GPU_LOADOP_LOAD;
                SDL_BlitGPUTexture(c, &blit);
            }
            continue;
        }
        if (!s.count || s.target == NONE)
            continue;
        if (!pass || target != s.target || (target == SHADOW && shadow != s.shadow)) {
            if (pass)
                SDL_EndGPURenderPass(pass);
            SDL_GPUColorTargetInfo into = {};
            into.texture = s.target == MAIN ? color : shadows[size_t(s.shadow)];
            into.load_op = SDL_GPU_LOADOP_LOAD, into.store_op = SDL_GPU_STOREOP_STORE;
            if (s.target == MAIN && four)                       // and `color` from it each time: a copy may come next
                into.texture = fine, into.resolve_texture = color, into.store_op = SDL_GPU_STOREOP_RESOLVE_AND_STORE;
            SDL_GPUDepthStencilTargetInfo deep = {};
            deep.texture = s.target != MAIN ? shadowDepth : four ? fineDepth : depth;
            deep.load_op = SDL_GPU_LOADOP_LOAD, deep.store_op = SDL_GPU_STOREOP_STORE;
            deep.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE, deep.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
            pass = SDL_BeginGPURenderPass(c, &into, 1, &deep);
            SDL_GPUBufferBinding corners = {points, 0}, numbers = {indices, 0};
            SDL_BindGPUVertexBuffers(pass, 0, &corners, 1);
            SDL_BindGPUIndexBuffer(pass, &numbers, SDL_GPU_INDEXELEMENTSIZE_32BIT);
            target = s.target, shadow = s.shadow, pipeline = -1;
            // the PS2 draws a pixel when its corner lies in the triangle, not its middle
            const float w = target == MAIN ? view : 128, h = target == MAIN ? 448 : 128;
            const float scale[8] = {2 / w, -2 / h, 1 / w - 1 + (target == MAIN ? 2 * side / w : 0), 1 - 1 / h, time, 0, 0, 0};
            SDL_PushGPUVertexUniformData(c, 0, scale, sizeof scale);
        }
        const int way = target != MAIN || !four ? 0 : s.state.alpha[1] > 0 && s.state.texture[2] > 0 ? 2 : 1;
        if (const int wanted = way * 12 + s.pipeline; pipeline != wanted)
            SDL_BindGPUGraphicsPipeline(pass, pipelines[way][s.pipeline / 6][s.pipeline % 6 / 2][s.pipeline & 1]), pipeline = wanted;
        const float sx = target == MAIN ? float(width) / view : float(shadowSize) / 128, sy = target == MAIN ? float(height) / 448 : float(shadowSize) / 128;
        const int across = target == MAIN ? width : shadowSize, down = target == MAIN ? height : shadowSize;
        // what reaches the edge of the game's picture goes on to the edge of a wider one
        const float left = target != MAIN ? float(s.copy[0]) : s.copy[0] <= 0 ? 0 : float(s.copy[0]) + side;
        const float right = target != MAIN ? float(s.copy[0] + s.copy[2]) : s.copy[0] + s.copy[2] >= 1279 ? view : float(s.copy[0] + s.copy[2]) + side;
        const int x0 = std::clamp(int(std::lround(left * sx)), 0, across), x1 = std::clamp(int(std::lround(right * sx)), 0, across);
        const int y0 = std::clamp(int(std::lround(float(s.copy[1]) * sy)), 0, down), y1 = std::clamp(int(std::lround(float(s.copy[1] + s.copy[3]) * sy)), 0, down);
        if (x1 <= x0 || y1 <= y0)
            continue;
        const SDL_Rect cut = {x0, y0, x1 - x0, y1 - y0};
        SDL_SetGPUScissor(pass, &cut);
        // (the interface's do not repeat: mixed with their other side they would get lines at the edges)
        const bool linear = choice->smooth || s.sampler >> 1, repeats = s.sampler >> 1 && s.sampler & 1;
        SDL_GPUTextureSamplerBinding binding = {s.bound, linear && s.own ? slanted[repeats] : samplers[linear][repeats]};
        SDL_BindGPUFragmentSamplers(pass, 0, &binding, 1);
        SDL_PushGPUFragmentUniformData(c, 0, &s.state, sizeof s.state);
        SDL_DrawGPUIndexedPrimitives(pass, s.count, 1, s.first, 0, 0);
    }
    if (pass)
        SDL_EndGPURenderPass(pass);
}

void Gpu::again(float time)
{
    SDL_GPUCommandBuffer *c = SDL_AcquireGPUCommandBuffer(in->device);
    in->encode(c, time), in->at = time;
    SDL_SubmitGPUCommandBuffer(c);
}

void Gpu::finish(float time)
{
    Inside &i = *in;
    i.followed = 0;
    if (between)
        i.findBefore();
    const double share = i.vertices.empty() ? 0 : double(i.followed) / double(i.vertices.size());
    counts = {long(i.order.size() / 3), long(i.steps.size()), long(i.pictures.size() - i.free.size()), long(i.fresh.size()), share, i.absent};
    i.absent = 0;
    SDL_GPUCommandBuffer *c = SDL_AcquireGPUCommandBuffer(i.device);
    const size_t vertexBytes = i.vertices.size() * sizeof(Point), orderBytes = i.order.size() * 4;
    size_t need = (vertexBytes + orderBytes + 255) & ~size_t(255);      // the textures begin at a multiple of 256
    for (auto &f : i.fresh)
        need += (f.pixels.size() + 255) & ~size_t(255);
    if (need > i.room || !i.points) {
        const size_t room = std::max(need + need / 2, size_t(32) << 20);
        if (i.staging)
            SDL_ReleaseGPUTransferBuffer(i.device, i.staging), SDL_ReleaseGPUBuffer(i.device, i.points), SDL_ReleaseGPUBuffer(i.device, i.indices);
        SDL_GPUTransferBufferCreateInfo t = {SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, Uint32(room), 0};
        i.staging = SDL_CreateGPUTransferBuffer(i.device, &t);
        SDL_GPUBufferCreateInfo b = {SDL_GPU_BUFFERUSAGE_VERTEX, Uint32(room), 0};
        i.points = SDL_CreateGPUBuffer(i.device, &b);
        b.usage = SDL_GPU_BUFFERUSAGE_INDEX;
        i.indices = SDL_CreateGPUBuffer(i.device, &b);
        i.room = room;
    }
    if (need) {
        uint8_t *to = (uint8_t *)SDL_MapGPUTransferBuffer(i.device, i.staging, true);
        SDL_GPUCopyPass *pass = nullptr;
        size_t at = 0;
        if (vertexBytes)
            memcpy(to, i.vertices.data(), vertexBytes), memcpy(to + vertexBytes, i.order.data(), orderBytes);
        at = vertexBytes + orderBytes;
        std::vector<size_t> places;
        for (auto &f : i.fresh) {
            at = (at + 255) & ~size_t(255);
            if (at + f.pixels.size() > i.room)
                break;
            places.push_back(at);
            memcpy(to + at, f.pixels.data(), f.pixels.size()), at += f.pixels.size();
        }
        SDL_UnmapGPUTransferBuffer(i.device, i.staging);
        pass = SDL_BeginGPUCopyPass(c);
        if (vertexBytes) {
            SDL_GPUTransferBufferLocation from = {i.staging, 0};
            SDL_GPUBufferRegion region = {i.points, 0, Uint32(vertexBytes)};
            SDL_UploadToGPUBuffer(pass, &from, &region, true);
            from.offset = Uint32(vertexBytes), region.buffer = i.indices, region.size = Uint32(orderBytes);
            SDL_UploadToGPUBuffer(pass, &from, &region, true);
        }
        for (size_t k = 0; k < places.size(); k++) {
            const Inside::Picture &p = i.pictures[size_t(i.fresh[k].picture)];
            SDL_GPUTextureTransferInfo from = {i.staging, Uint32(places[k]), Uint32(p.width), Uint32(p.height)};
            SDL_GPUTextureRegion region = {};
            region.texture = p.texture, region.w = Uint32(p.width), region.h = Uint32(p.height), region.d = 1;
            SDL_UploadToGPUTexture(pass, &from, &region, false);
        }
        SDL_EndGPUCopyPass(pass);
    }

    i.ownOnes();                                            // not before: what is fresh goes into the textures of the game's own size
    std::swap(i.drawn, i.steps);
    int shadow = -1, before = MAIN, copy = -1;
    for (Inside::Step &s : i.drawn) {
        if (s.target == SHADOW && before != SHADOW && size_t(++shadow) >= i.shadows.size() && !i.oneMore(i.shadows, i.shadowSize, i.shadowSize))
            shadow--;
        before = s.target, s.shadow = std::max(shadow, 0);
        if (s.target == COPY) {
            if (++copy >= 64 || (size_t(copy) >= i.copies.size() && !i.oneMore(i.copies, i.copyWide, i.copyHigh)))
                copy = 0;
            s.shadow = copy;
        } else if (s.picture != COPY && s.target == MAIN)
            copy = -1;                                      // something else was drawn: the next copy has to show it
        else if (s.picture == COPY)
            s.shadow = std::max(copy, 0);
        s.bound = s.picture == SHADOW ? i.shadows[size_t(s.shadow)] : s.picture == COPY ? i.copies[size_t(s.shadow)] : i.textureOf(s.picture), s.own = s.picture >= 0 && i.pictures[size_t(s.picture)].own;
    }
    i.night = night, i.between = between;
    i.encode(c, time), i.at = time;
    // Not more than two pictures wait for the card: where no window slows the game down, their memory would grow without end
    SDL_GPUFence *&oldest = i.sent[i.frame % 2];
    if (oldest) {
        const Uint64 from = SDL_GetTicksNS();
        SDL_WaitForGPUFences(i.device, true, &oldest, 1), SDL_ReleaseGPUFence(i.device, oldest);
        waited += double(SDL_GetTicksNS() - from) * 1e-9;
    }
    oldest = SDL_SubmitGPUCommandBufferAndAcquireFence(c);
    i.thisFrame.clear();
    std::swap(i.vertices, i.verticesBefore), std::swap(i.pieces, i.piecesBefore);
    i.vertices.clear(), i.pieces.clear(), i.order.clear(), i.steps.clear(), i.fresh.clear();
    i.lastStep = -1, i.strip = false;
    // what nobody has used for ten seconds goes
    if (++i.frame % 60 == 0)
        for (size_t n = 0; n < i.pictures.size(); n++) {
            Inside::Picture &p = i.pictures[n];
            if (p.texture && p.used < i.frame - 600) {
                SDL_ReleaseGPUTexture(i.device, p.texture);
                p.texture = nullptr;
                i.known.erase(i.names[int(n)]), i.names.erase(int(n));
                i.free.push_back(int(n));
            }
        }
    while (!i.gone.empty() && i.gone.front().second < i.frame - 1)
        SDL_ReleaseGPUTexture(i.device, i.gone.front().first), i.gone.erase(i.gone.begin());
    if (i.forgets)
        forget();
}

// A whole target through one of the two simple programs
void Gpu::Inside::through(SDL_GPUCommandBuffer *c, SDL_GPUTexture *to, SDL_GPUTexture *from, SDL_GPUGraphicsPipeline *with, SDL_GPULoadOp load, const float (&look)[8], const SDL_GPUViewport *where)
{
    SDL_GPUColorTargetInfo target = {};
    target.texture = to, target.load_op = load, target.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(c, &target, 1, nullptr);
    SDL_BindGPUGraphicsPipeline(pass, with);
    if (where)
        SDL_SetGPUViewport(pass, where);
    SDL_GPUTextureSamplerBinding binding = {from, samplers[from != over][0]};
    SDL_BindGPUFragmentSamplers(pass, 0, &binding, 1);
    SDL_PushGPUVertexUniformData(c, 0, look, sizeof look);
    SDL_PushGPUFragmentUniformData(c, 0, look, sizeof look);
    SDL_DrawGPUPrimitives(pass, 4, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
}

// The picture in the middle of the screen, and what lies over it
void Gpu::Inside::toScreen(SDL_GPUCommandBuffer *c, SDL_GPUTexture *screen, float w, float h)
{
    const float wide = w / h, picture = float(width) / float(height);
    through(c, screen, last, show, SDL_GPU_LOADOP_CLEAR, {1, 1, 1, 1, wide > picture ? picture / wide : 1, wide > picture ? 1 : wide / picture, 0, 0});
    if (over) {                                                 // as large as fits; it is made for this size
        const float times = std::min(w / float(overWidth), h / float(overHeight));
        through(c, screen, over, lay, SDL_GPU_LOADOP_LOAD, {1, 1, 1, 1, times * float(overWidth) / w, times * float(overHeight) / h, 1, 0});
    }
    if (corner) {
        const float room = h / 60;
        const SDL_GPUViewport where = {room, h - room - float(cornerHeight), float(cornerWidth), float(cornerHeight), 0, 1};
        through(c, screen, corner, lay, SDL_GPU_LOADOP_LOAD, {1, 1, 1, 1, 1, 1, 1, 0}, &where);
    }
    if (!sprites->empty()) {                                    // all in one pass: on a phone each costs as much as the whole screen
        SDL_GPUColorTargetInfo target = {};
        target.texture = screen, target.load_op = SDL_GPU_LOADOP_LOAD, target.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(c, &target, 1, nullptr);
        SDL_BindGPUGraphicsPipeline(pass, lay);
        const float look[8] = {1, 1, 1, 1, 1, 1, 1, 0};
        SDL_PushGPUVertexUniformData(c, 0, look, sizeof look), SDL_PushGPUFragmentUniformData(c, 0, look, sizeof look);
        for (const Sprite &s : *sprites) {
            if (size_t(s.picture) >= spriteTextures.size() || !spriteTextures[size_t(s.picture)])
                continue;
            const SDL_GPUViewport where = {s.x - s.size / 2, s.y - s.size / 2, s.size, s.size, 0, 1};
            const SDL_GPUTextureSamplerBinding binding = {spriteTextures[size_t(s.picture)], samplers[1][0]};
            SDL_SetGPUViewport(pass, &where), SDL_BindGPUFragmentSamplers(pass, 0, &binding, 1), SDL_DrawGPUPrimitives(pass, 4, 1, 0, 0);
        }
        SDL_EndGPURenderPass(pass);
    }
}

bool Gpu::present(const Look &look)
{
    Inside &i = *in;
    SDL_GPUCommandBuffer *c = SDL_AcquireGPUCommandBuffer(i.device);
    // The night has its own light and ignores the game's (which is black while a level is loaded). It moves with the pictures in between
    if (i.night.on && !i.painter.device) {
        i.painter.smooth = i.samplers[1][0], i.painter.repeating = i.samplers[1][1], i.painter.exact = i.samplers[0][0];
        if ((i.painter.bad = !i.painter.start(i.device, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM)))
            fprintf(stderr, "the night cannot be drawn here: %s\n", SDL_GetError());
    }
    if (!i.night.on && i.painter.device)
        i.painter.dropTargets();                            // the game itself needs the memory more
    const double nightTime = double(i.night.time) + (i.between ? (double(i.at) - 1) / 60 : 0);
    if (!i.night.on || !i.painter.draw(c, i.night, nightTime, i.color, i.depth, i.last, i.width, i.height))
        i.through(c, i.last, i.color, i.blur, SDL_GPU_LOADOP_LOAD, {look.red, look.green, look.blue, std::exchange(i.wasNight, night.on) ? 1.0f : std::clamp(look.fresh, 0.0f, 1.0f), 1, 1, 0, 0});       // as it is shown, mixed with the one before
    bool shown = false;
    SDL_GPUTexture *screen = nullptr;
    Uint32 w = 0, h = 0;
    const bool seen = i.window && !(SDL_GetWindowFlags(i.window) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED));
    const Uint64 from = SDL_GetTicksNS();
    const bool got = seen && SDL_WaitAndAcquireGPUSwapchainTexture(c, i.window, &screen, &w, &h) && screen;
    waited += double(SDL_GetTicksNS() - from) * 1e-9;
    if (got)
        i.toScreen(c, screen, float(w), float(h)), shown = true;
    SDL_SubmitGPUCommandBuffer(c);
    return shown;
}

std::vector<uint8_t> Gpu::screen(int width, int height)
{
    Inside &i = *in;
    const SDL_GPUTextureFormat format = SDL_GetGPUSwapchainTextureFormat(i.device, i.window);
    SDL_GPUTexture *t = i.make(format, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER, width, height);
    SDL_GPUCommandBuffer *c = SDL_AcquireGPUCommandBuffer(i.device);
    i.toScreen(c, t, float(width), float(height));
    SDL_SubmitGPUCommandBuffer(c);
    std::vector<uint8_t> all = i.read(t, width, height);
    SDL_ReleaseGPUTexture(i.device, t);
    if (format == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM || format == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM_SRGB)
        for (size_t k = 0; k < all.size(); k += 4)
            std::swap(all[k], all[k + 2]);
    return all;
}

std::vector<uint8_t> Gpu::picture() { return in->read(in->color, in->width, in->height); }

std::vector<uint8_t> Gpu::Inside::read(SDL_GPUTexture *what, int w, int h)
{
    const Uint32 size = Uint32(w * h * 4);
    SDL_GPUTransferBufferCreateInfo info = {SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, size, 0};
    SDL_GPUTransferBuffer *buffer = SDL_CreateGPUTransferBuffer(device, &info);
    SDL_GPUCommandBuffer *c = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUCopyPass *pass = SDL_BeginGPUCopyPass(c);
    SDL_GPUTextureRegion from = {};
    from.texture = what, from.w = Uint32(w), from.h = Uint32(h), from.d = 1;
    SDL_GPUTextureTransferInfo to = {buffer, 0, Uint32(w), Uint32(h)};
    SDL_DownloadFromGPUTexture(pass, &from, &to);
    SDL_EndGPUCopyPass(pass);
    SDL_GPUFence *fence = SDL_SubmitGPUCommandBufferAndAcquireFence(c);
    SDL_WaitForGPUFences(device, true, &fence, 1);
    SDL_ReleaseGPUFence(device, fence);
    std::vector<uint8_t> all(size);
    memcpy(all.data(), SDL_MapGPUTransferBuffer(device, buffer, false), size);
    SDL_UnmapGPUTransferBuffer(device, buffer);
    SDL_ReleaseGPUTransferBuffer(device, buffer);
    for (size_t k = 3; k < all.size(); k += 4)
        all[k] = 255;
    return all;
}
}  // namespace render
