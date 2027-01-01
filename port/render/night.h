// The night of the start screen (Gpu::Night): what is laid over the game's finished picture, and the numbers it is made of. Only gpu.cpp needs this.
// The shaders are shaders/night_*. All places and sizes are in the scene's measure: 1080 lines, whatever the picture has; across, 960 is the middle.
//
// One picture: the soft things (clouds, mist, how far the lights reach) in a smaller target; then the scene at full size, and the sparks on it; the bright parts of it made smaller six times and
// larger again; all of it through a film's curve into the picture that is shown. Noise and moon are made once, when the night is first needed.
#pragma once
#include "gpu.h"
#include "shaders_metal.h"
#include "shaders_night_metal.h"
#include "shaders_spirv.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace render {

struct NightPainter {
    // ---------------------------------------------------------------- what can be tuned
    struct Tuning {
        // the moon: where (from the middle and the top), how large, how bright
        float moonX = 250, moonY = 262, moonRadius = 60, moonLight = 1.12f;
        // the sky: above, below, and the light around the moon
        uint32_t skyTop = 0x050B16, skyBelow = 0x123842, skyHalo = 0x3E7480, moon = 0xCFE3E6, star = 0xD8E6F2;
        float haloLight = 1, starLight = 1;
        // clouds: from and to which thickness they appear, how much of the sky they hide, how much they shade themselves, their light close to the moon and far from it
        float cloudFrom = 0.46f, cloudTo = 0.74f, cloudCover = 0.86f, cloudShade = 2.2f, cloudNear = 1, cloudFar = 0.26f, veilLight = 0.18f;
        uint32_t cloudDark = 0x0A1822, cloudLight = 0x9FC0C6, veil = 0x2C5661;
        float wind = 7;                                     // how fast they drift, in lines a second; the other layers go by it
        double opening = 243;                               // seconds that the sky is ahead: which clouds there are at the beginning
        // the town: colourfulness, brightness, contrast, how much the distance takes
        float colourful = 1.25f, bright = 1.15f, contrast = 7.5f, distance = 0.6f;
        float tint[3] = {0.92f, 0.98f, 1.12f};
        uint32_t far = 0x10323C, rim = 0x8FC0CC;
        float farLight = 0.16f, rimLight = 1.9f;
        // torches and lamps: colours (light, not as on a screen), in the air near and far, on what stands around them near and far
        float torch[3] = {1, 0.40f, 0.11f}, lamp[3] = {1, 0.62f, 0.16f};
        float airNear = 0.13f, airFar = 0.040f, onNear = 9.5f, onFar = 2.6f;
        float flicker = 0.22f, lampBreath = 0.05f;          // how much they change
        float flame[3] = {2.3f, 1.25f, 0.55f};              // the game's own flames, over the sky
        // the mist: how thick, where it begins and where it is full (lines), how much moonlight lies in it; how fast it drifts
        float mist = 1, mistFrom = 640, mistFull = 1000, mistMoon = 0.80f, mistWarm = 0.15f, mistWind = 11;
        uint32_t mistDark = 0x123039, mistLight = 0x62969F;
        // the dark side for the menu
        uint32_t calm = 0x040A12;
        float calmLight = 0.55f, calmStrength = 0.80f;
        float glowBreath = 0.16f;                           // the light beside the chosen line
        // sparks over every torch, fireflies
        int sparks = 16, fireflies = 46;
        float sparkLight = 1.3f, fireflyLight = 1.3f;
        // the lens: what begins to spread and what does fully, the most of one point, how much; for each size, from fine (two lines) to wide (64)
        float bloomFrom = 0.45f, bloomFull = 1.5f, bloomMost = 3, bloom = 1;
        float bloomSizes[6] = {0.13f, 0.09f, 0.09f, 0.07f, 0.06f, 0.10f};
        float exposure = 0.82f, corners = 1.05f, grain = 0.011f;
        int softLines = 720;                                // of the smaller target for the soft things
    } t;

    // ---------------------------------------------------------------- what the shaders read: the block Night in shaders/night_*.frag, line by line
    struct Numbers {
        float size[4], state[4], pass[4], moon[4], glow[4], winds[4][4];
        float skyTop[4], skyBelow[4], skyHalo[4], cloud[4], cloudDark[4], cloudLight[4], veil[4], moonColor[4], star[4];
        float town[4], townTint[4], townFar[4], rim[4], torch[4], lamp[4], halo[4], mist[4], mistDark[4], mistLight[4], mistWarm[4], flame[4], calm[4], bloom[4], lens[4];
        float lights[16][4];
    } n = {};
    enum { DOTS = 120, SIZES = 6 };                         // (a block of numbers may have 4096 bytes)
    struct Dots { float scale[4], places[DOTS][4], colors[DOTS][4]; };

    SDL_GPUDevice *device = nullptr;
    enum { BAKE, FIELDS, SCENE, BLOOM, SHOW, DOT, KINDS };
    SDL_GPUGraphicsPipeline *pipelines[KINDS] = {};
    SDL_GPUTexture *noise = nullptr, *moon = nullptr;
    SDL_GPUTexture *soft[3] = {}, *scene = nullptr, *down[SIZES] = {}, *up[SIZES] = {};
    int width = 0, height = 0, softWidth = 0, softHeight = 0, sizes[SIZES][2] = {};
    uint32_t count = 0;                                     // pictures, for the grain
    bool bad = false;                                       // something is missing on this machine: the game's picture is shown as it is
    static const SDL_GPUTextureFormat LIGHT = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
    SDL_GPUSampler *smooth = nullptr, *repeating = nullptr, *exact = nullptr;       // the renderer's

    SDL_GPUTexture *make(int w, int h, int levels = 1)
    {
        SDL_GPUTextureCreateInfo info = {};
        info.type = SDL_GPU_TEXTURETYPE_2D, info.format = LIGHT, info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        info.width = Uint32(std::max(w, 1)), info.height = Uint32(std::max(h, 1)), info.layer_count_or_depth = 1, info.num_levels = Uint32(levels);
        return SDL_CreateGPUTexture(device, &info);
    }
    void drop(SDL_GPUTexture *&x)
    {
        if (x)
            SDL_ReleaseGPUTexture(device, x);
        x = nullptr;
    }
    void dropTargets()
    {
        for (SDL_GPUTexture *&x : soft)
            drop(x);
        for (int k = 0; k < SIZES; k++)
            drop(down[k]), drop(up[k]);
        drop(scene), width = height = 0;
    }
    void end()
    {
        if (!device)
            return;
        dropTargets(), drop(noise), drop(moon);
        for (SDL_GPUGraphicsPipeline *&p : pipelines)
            if (p)
                SDL_ReleaseGPUGraphicsPipeline(device, p), p = nullptr;
    }

    static float even(unsigned v) { return std::pow(float(v & 255) / 255, 2.2f); }
    static void color(float (&to)[4], uint32_t hex, float w = 0, float times = 1) { to[0] = even(hex >> 16) * times, to[1] = even(hex >> 8) * times, to[2] = even(hex) * times, to[3] = w; }
    static void set(float (&to)[4], float x, float y, float z, float w) { to[0] = x, to[1] = y, to[2] = z, to[3] = w; }

    bool start(SDL_GPUDevice *d, SDL_GPUTextureFormat shown)
    {
        device = d;
        const SDL_GPUShaderFormat takes = SDL_GetGPUShaderFormats(device);
        auto shader = [&](const char *metal, const char *entry, const uint32_t *spirv, size_t size, int samplers, bool vertex = false) {
            SDL_GPUShaderCreateInfo info = {};
            const bool msl = takes & SDL_GPU_SHADERFORMAT_MSL;
            info.code = msl ? (const Uint8 *)metal : (const Uint8 *)spirv, info.code_size = msl ? strlen(metal) : size;
            info.entrypoint = msl ? entry : "main", info.format = msl ? SDL_GPU_SHADERFORMAT_MSL : SDL_GPU_SHADERFORMAT_SPIRV;
            info.stage = vertex ? SDL_GPU_SHADERSTAGE_VERTEX : SDL_GPU_SHADERSTAGE_FRAGMENT, info.num_samplers = Uint32(samplers), info.num_uniform_buffers = 1;
            return SDL_CreateGPUShader(device, &info);
        };
#define NIGHT_SHADER(NAME, ENTRY, ...) shader(NAME##_METAL, ENTRY, NAME##_SPIRV, sizeof NAME##_SPIRV, __VA_ARGS__)
        SDL_GPUShader *whole = shader(SHOW_METAL, "showVertex", SHOW_VERT_SPIRV, sizeof SHOW_VERT_SPIRV, 0, true), *dots = NIGHT_SHADER(NIGHT_DOT_VERT, "nightDotVertex", 0, true);
        SDL_GPUShader *fragments[KINDS] = {NIGHT_SHADER(NIGHT_BAKE_FRAG, "nightBakeFragment", 0), NIGHT_SHADER(NIGHT_FIELDS_FRAG, "nightFieldsFragment", 1), NIGHT_SHADER(NIGHT_SCENE_FRAG, "nightSceneFragment", 6),
                                           NIGHT_SHADER(NIGHT_BLOOM_FRAG, "nightBloomFragment", 2), NIGHT_SHADER(NIGHT_SHOW_FRAG, "nightShowFragment", 2), NIGHT_SHADER(NIGHT_DOT_FRAG, "nightDotFragment", 1)};
#undef NIGHT_SHADER
        bool good = whole && dots;
        for (int k = 0; k < KINDS; k++) {
            SDL_GPUColorTargetDescription targets[3] = {};
            for (auto &x : targets)
                x.format = k == SHOW ? shown : LIGHT;
            if (k == DOT) {                                 // light is added
                targets[0].blend_state.enable_blend = true;
                targets[0].blend_state.color_blend_op = targets[0].blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
                targets[0].blend_state.src_color_blendfactor = targets[0].blend_state.dst_color_blendfactor = targets[0].blend_state.src_alpha_blendfactor = targets[0].blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            }
            SDL_GPUGraphicsPipelineCreateInfo info = {};
            info.rasterizer_state.enable_depth_clip = true;
            info.vertex_shader = k == DOT ? dots : whole, info.fragment_shader = fragments[k];
            info.primitive_type = k == DOT ? SDL_GPU_PRIMITIVETYPE_TRIANGLELIST : SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP;
            info.target_info.color_target_descriptions = targets, info.target_info.num_color_targets = k == FIELDS ? 3 : 1;
            pipelines[k] = good && fragments[k] ? SDL_CreateGPUGraphicsPipeline(device, &info) : nullptr;
            good = good && pipelines[k];
        }
        for (SDL_GPUShader *s : fragments)
            if (s)
                SDL_ReleaseGPUShader(device, s);
        for (SDL_GPUShader *s : {whole, dots})
            if (s)
                SDL_ReleaseGPUShader(device, s);
        if (!good)
            return false;
        // the noise, with smaller copies of itself, and the moon
        noise = make(1024, 1024, 11), moon = make(512, 512, 10);
        if (!noise || !moon)
            return false;
        SDL_GPUCommandBuffer *c = SDL_AcquireGPUCommandBuffer(device);
        n.pass[0] = 0, pass(c, BAKE, {noise}, {}, 1024, 1024);
        n.pass[0] = 1, pass(c, BAKE, {moon}, {}, 512, 512);
        SDL_GenerateMipmapsForGPUTexture(c, noise), SDL_GenerateMipmapsForGPUTexture(c, moon);
        return SDL_SubmitGPUCommandBuffer(c);
    }
    bool targets(int w, int h)
    {
        if (w == width && h == height)
            return true;
        dropTargets();
        softHeight = std::min(t.softLines, std::max(h / 2, 1)), softWidth = std::max(1, int(std::lround(double(w) * softHeight / h)));
        bool good = (scene = make(w, h));
        for (SDL_GPUTexture *&x : soft)
            good = (x = make(softWidth, softHeight)) && good;
        for (int k = 0; k < SIZES; k++) {                   // always the same sizes, so that the light spreads alike in every picture
            sizes[k][1] = std::max(1, (540 + (1 << k) / 2) >> k), sizes[k][0] = std::max(1, int(std::lround(double(w) * sizes[k][1] / h)));
            good = (down[k] = make(sizes[k][0], sizes[k][1])) && good;
            if (k < SIZES - 1)
                good = (up[k] = make(sizes[k][0], sizes[k][1])) && good;
        }
        if (good)
            width = w, height = h;
        return good;
    }

    // One program over a whole target
    struct From { SDL_GPUTexture *texture; SDL_GPUSampler *sampler; };
    SDL_GPURenderPass *begin(SDL_GPUCommandBuffer *c, int kind, std::initializer_list<SDL_GPUTexture *> to, std::initializer_list<From> from, int w, int h)
    {
        n.size[0] = float(w), n.size[1] = float(h), n.size[2] = 1080.0f / float(h), n.size[3] = 960 - n.state[3] / 2;
        SDL_GPUColorTargetInfo targets[3] = {};
        Uint32 count = 0;
        for (SDL_GPUTexture *x : to)
            targets[count].texture = x, targets[count].load_op = SDL_GPU_LOADOP_DONT_CARE, targets[count].store_op = SDL_GPU_STOREOP_STORE, targets[count++].cycle = true;
        SDL_GPURenderPass *p = SDL_BeginGPURenderPass(c, targets, count, nullptr);
        SDL_BindGPUGraphicsPipeline(p, pipelines[kind]);
        SDL_GPUTextureSamplerBinding bindings[8];
        Uint32 bound = 0;
        for (const From &f : from)
            bindings[bound++] = {f.texture, f.sampler};
        if (bound)
            SDL_BindGPUFragmentSamplers(p, 0, bindings, bound);
        static const float look[8] = {1, 1, 1, 1, 1, 1, 0, 0};
        SDL_PushGPUVertexUniformData(c, 0, look, sizeof look);
        SDL_PushGPUFragmentUniformData(c, 0, &n, sizeof n);
        SDL_DrawGPUPrimitives(p, 4, 1, 0, 0);
        return p;
    }
    void pass(SDL_GPUCommandBuffer *c, int kind, std::initializer_list<SDL_GPUTexture *> to, std::initializer_list<From> from, int w, int h) { SDL_EndGPURenderPass(begin(c, kind, to, from, w, h)); }

    // ---------------------------------------------------------------- what moves
    static float random(uint32_t x, uint32_t y, uint32_t s = 0)
    {
        uint32_t h = x * 374761393u + y * 668265263u + s * 2246822519u;
        h = (h ^ h >> 13) * 1274126177u;
        return float((h ^ h >> 16) & 0xFFFFFF) / 16777216.0f;
    }
    static double wander(double t, uint32_t s)              // from -1 to 1, without jumps and without coming back
    {
        const double a = std::floor(t), f = t - a, u = f * f * f * (f * (f * 6 - 15) + 10);
        const uint32_t i = uint32_t(int64_t(a));
        return 2 * (random(i, s, 51) * (1 - u) + random(i + 1, s, 51) * u) - 1;
    }
    static float around(double x) { return float(x - std::floor(x)); }
    static float rise(float a, float b, float x) { const float k = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return k * k * (3 - 2 * k); }

    void numbers(const Gpu::Night &night, double time)
    {
        const float wide = 1080.0f * float(width) / float(height), left = 960 - wide / 2;
        const float town = std::clamp(night.town, 0.0f, 1.0f);
        set(n.state, town, std::clamp(night.calm, 0.0f, 1.0f), float(count++ % 100000), wide);
        // in a narrower window it makes room for the name, which begins at the left: 1115 of these lines with its vine
        set(n.moon, std::min(std::max(960 + t.moonX, left + 1215), std::max(960 + t.moonX, left + wide - 110)), t.moonY, t.moonRadius, t.moonLight);
        set(n.pass, 0, float(std::fmod(time, 6283.185307179586)), 0, 0);        // the stars' twinkling
        // how far everything has drifted, in pieces of the noise. The warps go other ways: so clouds change while they wander, and never come back as they were
        const double w = t.wind * (time + t.opening), m = t.mistWind * (time + t.opening);
        auto drift = [&](float (&to)[4], double x, double y, double u, double v) { set(to, around(x), around(y), around(u), around(v)); };
        drift(n.winds[0], 0.12 - w * 0.000275, 0.31 + w * 0.00004, 0.43 + w * 0.00009, 0.17 - w * 0.00013);
        drift(n.winds[1], 0.55 - w * 0.00016, 0.08 - w * 0.00003, 0.71 - w * 0.00006, 0.62 + w * 0.00010);
        drift(n.winds[2], 0.21 - m * 0.000265, 0.47 + m * 0.00007, 0.83 + m * 0.00012, 0.29 + m * 0.00016);
        drift(n.winds[3], 0.64 - m * 0.00066, 0.77 - m * 0.00012, 0, 0);
        color(n.skyTop, t.skyTop), color(n.skyBelow, t.skyBelow), color(n.skyHalo, t.skyHalo, t.haloLight), color(n.moonColor, t.moon), color(n.star, t.star, t.starLight);
        set(n.cloud, t.cloudFrom, t.cloudTo, t.cloudCover, t.cloudShade);
        color(n.cloudDark, t.cloudDark, t.cloudNear), color(n.cloudLight, t.cloudLight, t.cloudFar), color(n.veil, t.veil, t.veilLight);
        set(n.town, t.colourful, t.bright, t.contrast, t.distance), set(n.townTint, t.tint[0], t.tint[1], t.tint[2], 0);
        color(n.townFar, t.far, 0, t.farLight), color(n.rim, t.rim, t.rimLight);
        set(n.torch, t.torch[0], t.torch[1], t.torch[2], 0), set(n.lamp, t.lamp[0], t.lamp[1], t.lamp[2], 0), set(n.halo, t.airNear, t.airFar, t.onNear, t.onFar);
        set(n.mist, t.mist, t.mistFrom, t.mistFull, t.mistMoon), color(n.mistDark, t.mistDark), color(n.mistLight, t.mistLight), set(n.mistWarm, 1, 0.45f, 0.14f, t.mistWarm);
        set(n.flame, t.flame[0], t.flame[1], t.flame[2], 0), color(n.calm, t.calm, t.calmStrength, t.calmLight);
        set(n.bloom, t.bloomFrom, t.bloomFull, t.bloomMost, t.bloom), set(n.lens, t.exposure, t.corners, t.grain, 0);
        const float breath = 1 + t.glowBreath * float(0.62 * std::sin(time * 1.35) + 0.38 * wander(time * 1.7, 900));
        set(n.glow, night.glowX * wide + left, night.glowY * 1080, std::max(0.0f, night.glow) * breath, 0);
        memset(n.lights, 0, sizeof n.lights);
        for (int k = 0; k < std::clamp(night.count, 0, 16); k++) {
            const auto &l = night.lights[k];
            const uint32_t s = uint32_t(k);
            const double quick = 0.5 * wander(time * 2.3, 100 + s) + 0.32 * wander(time * 5.9, 130 + s) + 0.18 * wander(time * 13.1, 160 + s);
            const double change = l.lamp ? t.lampBreath * wander(time * 0.7, 190 + s) : t.flicker * quick;
            const float lit = l.strength * rise(0.35f, 1, town) * float(1 + change);
            set(n.lights[k], l.x * wide + left + (l.lamp ? 0 : 3 * float(wander(time * 3.1, 220 + s))), l.y * 1080 + (l.lamp ? 0 : 3 * float(wander(time * 3.7, 250 + s))), std::max(0.0f, lit), l.lamp ? 1 : 0);
        }
    }

    // Sparks that rise from the torches and fireflies over the mist; each begins and ends dark, and begins again elsewhere
    std::vector<std::array<float, 8>> dots;
    void dot(float x, float y, float radius, float near, float r, float g, float b, float k)
    {
        if (k <= 0.002f)
            return;
        const float real = std::max(radius, 0.8f * 1080 / float(height));         // not smaller than a pixel: that would glitter
        k *= radius * radius / (real * real);
        dots.push_back({x, y, real, near, r * k, g * k, b * k, 0});
    }
    void fly(const Gpu::Night &night, double time)
    {
        const float wide = n.state[3], left = 960 - wide / 2, town = n.state[0];
        dots.clear();
        for (int k = 0; k < std::clamp(night.count, 0, 16); k++) {
            const auto &l = night.lights[k];
            if (l.lamp || l.strength <= 0)
                continue;
            const float x0 = l.x * wide + left, y0 = l.y * 1080;
            for (int i = 0; i < int(5 + float(t.sparks - 5) * std::min(l.strength, 1.0f)); i++) {
                const uint32_t who = uint32_t(k * 64 + i);
                const double life = 2.6 + 3.2 * random(who, 1, 61), at = time / life + random(who, 2, 61);
                const uint32_t turn = uint32_t(int64_t(std::floor(at)));
                const float a = float(at - std::floor(at)), q = random(who, turn, 62), high = (70 + 120 * random(who, turn, 63)) * std::pow(a, 0.82f);
                const float sway = float(wander(at * life * 0.9 + who * 7.3, 300 + who)) * 15 * a + float(wander(at * life * 2.6 + who * 3.1, 400 + who)) * 4 * a;
                const float k = (1 - a) * rise(0, 0.10f, a) * (0.25f + 0.75f * random(who, turn, 64)) * (0.8f + 0.2f * float(wander(time * 9, 500 + who)));
                dot(x0 + (q - 0.5f) * 14 + (q - 0.35f) * 62 * a + 20 * a * a + sway, y0 - 16 - high, 0.75f + 0.55f * random(who, turn, 65), 0, 1, 0.36f - 0.10f * a, 0.07f, t.sparkLight * k * rise(0.5f, 1, town));
            }
        }
        for (int i = 0; i < t.fireflies; i++) {
            const uint32_t who = uint32_t(i);
            const double life = 9 + 9 * random(who, 1, 70), at = time / life + random(who, 2, 70);
            const uint32_t turn = uint32_t(int64_t(std::floor(at)));
            const float a = float(at - std::floor(at)), deep = random(who, turn, 73), near = 0.55f + 0.9f * deep * deep;
            const double s = time * (0.16 + 0.10 * random(who, 3, 70));
            const float x = left + wide * (0.36f + 0.62f * random(who, turn, 71)) + 46 * near * float(wander(s, 600 + who)) + 9 * near * float(wander(s * 4.3, 650 + who));
            const float y = 560 + 430 * std::pow(random(who, turn, 72), 0.8f) + 30 * near * float(wander(s * 1.2 + 9, 700 + who)) + 7 * near * float(wander(s * 4.9, 750 + who));
            const float pulse = float(0.5 + 0.5 * std::sin(time * (0.9 + 0.8 * random(who, 4, 70)) + 6.283 * random(who, 5, 70)));
            const float k = rise(0, 0.16f, a) * rise(1, 0.80f, a) * (0.12f + 0.88f * pulse * pulse) * (0.25f + 0.8f * random(who, turn, 74));
            dot(x, y, 0.75f + 1.15f * deep * deep * deep, 600 + 1500 * deep, 0.62f, 0.95f, 0.30f, t.fireflyLight * k);
        }
    }

    // ---------------------------------------------------------------- one picture, from the game's colours and depths into `to`; false: it cannot be done here
    bool draw(SDL_GPUCommandBuffer *c, const Gpu::Night &night, double time, SDL_GPUTexture *color, SDL_GPUTexture *depth, SDL_GPUTexture *to, int w, int h)
    {
        if (bad || !targets(w, h))
            return false;
        numbers(night, time), fly(night, time);
        pass(c, FIELDS, {soft[0], soft[1], soft[2]}, {{noise, repeating}}, softWidth, softHeight);
        SDL_GPURenderPass *p = begin(c, SCENE, {scene}, {{color, exact}, {depth, exact}, {soft[0], smooth}, {soft[1], smooth}, {soft[2], smooth}, {moon, smooth}}, w, h);
        if (!dots.empty()) {
            SDL_BindGPUGraphicsPipeline(p, pipelines[DOT]);
            const SDL_GPUTextureSamplerBinding binding = {depth, exact};
            SDL_BindGPUFragmentSamplers(p, 0, &binding, 1);
            for (size_t from = 0; from < dots.size(); from += DOTS) {
                Dots d = {};
                const size_t many = std::min(dots.size() - from, size_t(DOTS));
                set(d.scale, 1 / n.state[3], -n.size[3] / n.state[3], 1 / 1080.0f, float(many));
                for (size_t k = 0; k < many; k++)
                    memcpy(d.places[k], &dots[from + k][0], 16), memcpy(d.colors[k], &dots[from + k][4], 16);
                SDL_PushGPUVertexUniformData(c, 0, &d, sizeof d);
                SDL_DrawGPUPrimitives(p, Uint32(many * 6), 1, 0, 0);
            }
        }
        SDL_EndGPURenderPass(p);
        for (int k = 0; k < SIZES; k++)
            set(n.pass, k ? 1 : 0, 0, 0, 0), pass(c, BLOOM, {down[k]}, {{k ? down[k - 1] : scene, smooth}, {noise, smooth}}, sizes[k][0], sizes[k][1]);
        for (int k = SIZES - 2; k >= 0; k--) {              // the widest one comes in with its share at the first step
            set(n.pass, 2, t.bloomSizes[k], k == SIZES - 2 ? t.bloomSizes[k + 1] : 1, 0);
            pass(c, BLOOM, {up[k]}, {{down[k], smooth}, {k == SIZES - 2 ? down[k + 1] : up[k + 1], smooth}}, sizes[k][0], sizes[k][1]);
        }
        n.bloom[3] = t.bloom;
        pass(c, SHOW, {to}, {{scene, smooth}, {up[0], smooth}}, w, h);
        return true;
    }
};
}  // namespace render
