// The night's shaders for Metal, made by shaders.py from shaders/night_*: not to be changed by hand.
// From the text 86d8ec5f7cc28459
#pragma once
static const char *const NIGHT_BAKE_FRAG_METAL = R"(
#include <metal_stdlib>
using namespace metal;
#define vec2 float2
#define vec3 float3
#define vec4 float4
#define uvec2 uint2
struct Night {
    vec4 size;                                          // of this target: width, height; how much of the scene's measure (1080 lines) a pixel is; where its left edge lies in it
    vec4 state;                                         // town, calm, number of the picture (for the grain), width of the scene
    vec4 pass;                                          // what differs between passes with the same program
    vec4 moon;                                          // x, y, radius, brightness
    vec4 glow;                                          // x, y, strength, width
    vec4 winds[4];                                      // how far each layer of the noise has wandered: clouds, their warp; veil, its warp; mist, its warp; small mist, -
    vec4 skyTop, skyBelow, skyHalo;                     // colours; w of skyHalo: how strong
    vec4 cloud;                                         // thinnest and thickest, cover, shadow in itself
    vec4 cloudDark, cloudLight, veil;                   // colours; w: light near the moon, far from it, strength
    vec4 moonColor, star;                               // colours; w of star: how bright
    vec4 town;                                          // colourfulness, brightness, contrast, how much is lost in the distance
    vec4 townTint, townFar, rim;                        // colours; w of rim: strength
    vec4 torch, lamp;                                   // colours
    vec4 halo;                                          // of a light in the air: near, far; on what stands near it: near, far
    vec4 mist;                                          // strength, where its sea begins and is full (lines), light in it
    vec4 mistDark, mistLight, mistWarm;                 // colours; w of mistWarm: how strong
    vec4 flame;                                         // colour that the game's own flames are multiplied by, brightness they are seen from
    vec4 calm;                                          // colour of the dark side, strength
    vec4 bloom;                                         // brightness it begins and is full at, the most that one point gives, strength
    vec4 lens;                                          // brightness of the whole, darker corners, grain, -
    vec4 lights[16];                                    // x, y, strength, 1: a lamp
};
struct In { float4 position [[position]]; vec2 uv; };
struct Out { vec4 result [[color(0)]]; };
#define texture(t, at) t.sample(t##S, at)
#define gl_VertexIndex int(vertexNumber)
#define gl_Position position
#define gl_FragCoord position
struct Shader {
constant Night &n;
float4 position;
vec2 uv;
vec4 result;
float random(uint x, uint y, uint s)
{
    uint h = x * 374761393u + y * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xFFFFFFu) / 16777216.0;
}
float noise(vec2 p, uint cells, uint s)                 // comes back after so many cells
{
    vec2 f = p - floor(p);
    const uint x = uint(floor(p.x)) % cells, y = uint(floor(p.y)) % cells;
    f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    return mix(mix(random(x, y, s), random((x + 1u) % cells, y, s), f.x), mix(random(x, (y + 1u) % cells, s), random((x + 1u) % cells, (y + 1u) % cells, s), f.x), f.y);
}
float layers(vec2 p, uint cells, int count, uint s)     // p from 0 to 1
{
    float a = 0.5, all = 0.0;
    for (int i = 0; i < count; i++) {
        all += a * noise(p * float(cells), cells, s + uint(i));
        a *= 0.5, cells *= 2u;
    }
    return all;
}
// How high the moon's ground is at a place, and how bright (y)
vec2 ground(vec2 p)
{
    const vec2 q = p * 0.25 + 0.5;
    const float wide = layers(q, 7u, 6, 71u), fine = layers(q, 40u, 5, 91u);
    vec2 w = p + vec2(layers(q, 9u, 5, 101u) - 0.5, layers(q, 9u, 5, 111u) - 0.5) * 0.42;
    // seas of dark stone: round, run into each other
    float sea = 0.0;
    sea += exp(-dot(w - vec2(-0.34, -0.36), w - vec2(-0.34, -0.36)) * 13.0);
    sea += exp(-dot(w - vec2(0.16, -0.42), w - vec2(0.16, -0.42)) * 26.0) * 0.9;
    sea += exp(-dot(w - vec2(0.42, -0.14), w - vec2(0.42, -0.14)) * 22.0) * 0.9;
    sea += exp(-dot(w - vec2(-0.56, 0.10), w - vec2(-0.56, 0.10)) * 12.0) * 0.8;
    sea += exp(-dot(w - vec2(-0.16, 0.30), w - vec2(-0.16, 0.30)) * 30.0) * 0.65;
    sea += exp(-dot(w - vec2(0.62, 0.20), w - vec2(0.62, 0.20)) * 40.0) * 0.7;
    sea += exp(-dot(w - vec2(0.02, -0.70), w - vec2(0.02, -0.70)) * 30.0) * 0.5;
    sea += exp(-dot(w - vec2(-0.05, 0.02), w - vec2(-0.05, 0.02)) * 16.0) * 0.45;
    sea = smoothstep(0.26, 0.80, sea + (wide - 0.5) * 1.1);
    float high = (fine - 0.5) * 0.055 * (1.0 - 0.75 * sea) - sea * 0.02, bright = 1.0 - 0.60 * sea + (fine - 0.5) * 0.24 + (wide - 0.5) * 0.24;
    for (uint i = 0u; i < 150u; i++) {
        const vec2 c = vec2(random(i, 1u, 5u), random(i, 2u, 5u)) * 2.0 - 1.0;
        const float size = 0.012 + 0.085 * pow(random(i, 3u, 5u), 7.0), d = length(p - c) / size;
        if (d > 2.2) continue;
        const float bowl = 1.0 - smoothstep(0.45, 1.0, d), wall = exp(-(d - 1.0) * (d - 1.0) * 14.0);
        high += size * (0.24 * wall - 0.26 * bowl) * (1.0 - 0.5 * sea);
        bright += 0.10 * wall - 0.05 * bowl;
    }
    // two young ones, with rays
    for (int i = 0; i < 2; i++) {
        const vec2 c = i == 0 ? vec2(0.12, 0.66) : vec2(-0.52, -0.02), v = p - c;
        const float d = length(v), size = i == 0 ? 0.055 : 0.035;
        const vec2 way = v / max(d, 0.001);
        const float ray = smoothstep(0.42, 0.80, noise(way * 5.0 + 20.0, 64u, 7u + uint(i))) * (0.6 + 0.8 * noise(p * 14.0 + 20.0, 64u, 9u));
        bright += 0.34 * ray * exp(-d / (size * 7.0)) + 0.30 * exp(-d * d / (size * size * 2.4));
        high += size * 0.22 * exp(-(d / size - 1.0) * (d / size - 1.0) * 12.0);
    }
    return vec2(high, bright);
}
void run()
{
    if (n.pass.x < 0.5) {
        result = vec4(layers(uv, 8u, 7, 11u), layers(uv, 8u, 7, 21u), layers(uv, 8u, 7, 31u), layers(uv, 8u, 7, 41u));
        return;
    }
    const vec2 p = (uv * 2.0 - 1.0) * 1.04;             // a little of nothing around it
    const float r2 = dot(p, p), up = sqrt(max(0.0, 1.0 - r2));
    const vec2 place = p / max(0.35, 0.45 + 0.55 * up);  // the ground is seen from the side towards the edge
    const float e = 0.006;
    const vec2 here = ground(place);
    const float gx = (ground(place + vec2(e, 0.0)).x - here.x) / e, gy = (ground(place + vec2(0.0, e)).x - here.x) / e;
    const vec3 normal = normalize(vec3(p - vec2(gx, gy) * 0.55, up + 0.12));
    const vec3 sun = normalize(vec3(0.42, -0.40, 0.95));
    const float light = pow(max(0.0, dot(normal, sun)), 0.8);
    result = vec4(max(0.0, here.y) * (0.12 + 0.98 * light), 0.0, 0.0, 1.0);
}
};
#undef texture
fragment Out nightBakeFragment(In in [[stage_in]], constant Night &n [[buffer(0)]])
{
    Shader s = {n, in.position, in.uv};
    s.run();
    return {s.result};
}
)";
static const char *const NIGHT_FIELDS_FRAG_METAL = R"(
#include <metal_stdlib>
using namespace metal;
#define vec2 float2
#define vec3 float3
#define vec4 float4
#define uvec2 uint2
struct Night {
    vec4 size;                                          // of this target: width, height; how much of the scene's measure (1080 lines) a pixel is; where its left edge lies in it
    vec4 state;                                         // town, calm, number of the picture (for the grain), width of the scene
    vec4 pass;                                          // what differs between passes with the same program
    vec4 moon;                                          // x, y, radius, brightness
    vec4 glow;                                          // x, y, strength, width
    vec4 winds[4];                                      // how far each layer of the noise has wandered: clouds, their warp; veil, its warp; mist, its warp; small mist, -
    vec4 skyTop, skyBelow, skyHalo;                     // colours; w of skyHalo: how strong
    vec4 cloud;                                         // thinnest and thickest, cover, shadow in itself
    vec4 cloudDark, cloudLight, veil;                   // colours; w: light near the moon, far from it, strength
    vec4 moonColor, star;                               // colours; w of star: how bright
    vec4 town;                                          // colourfulness, brightness, contrast, how much is lost in the distance
    vec4 townTint, townFar, rim;                        // colours; w of rim: strength
    vec4 torch, lamp;                                   // colours
    vec4 halo;                                          // of a light in the air: near, far; on what stands near it: near, far
    vec4 mist;                                          // strength, where its sea begins and is full (lines), light in it
    vec4 mistDark, mistLight, mistWarm;                 // colours; w of mistWarm: how strong
    vec4 flame;                                         // colour that the game's own flames are multiplied by, brightness they are seen from
    vec4 calm;                                          // colour of the dark side, strength
    vec4 bloom;                                         // brightness it begins and is full at, the most that one point gives, strength
    vec4 lens;                                          // brightness of the whole, darker corners, grain, -
    vec4 lights[16];                                    // x, y, strength, 1: a lamp
};
struct In { float4 position [[position]]; vec2 uv; };
struct Out { vec4 clouds [[color(0)]]; vec4 mist [[color(1)]]; vec4 reach [[color(2)]]; };
#define texture(t, at) t.sample(t##S, at)
#define gl_VertexIndex int(vertexNumber)
#define gl_Position position
#define gl_FragCoord position
struct Shader {
constant Night &n;
texture2d<float> noise; sampler noiseS;
float4 position;
vec2 uv;
vec4 clouds;
vec4 mist;
vec4 reach;
float sky(vec2 p, vec4 wind)                            // a field of clouds, stretched, pulled out of shape by another one
{
    const vec2 w = texture(noise, p * vec2(0.0002125, 0.000425) + wind.zw).xy;
    return texture(noise, p * vec2(0.000275, 0.000775) + w * vec2(0.1875, 0.2) + wind.xy).z;
}
void run()
{
    const vec2 p = vec2(uv.x * n.state.w + n.size.w, uv.y * 1080.0);
    const vec2 toMoon = n.moon.xy - p;
    const float r = length(toMoon);
    const vec2 way = toMoon / (r + 40.0);
    // the clouds; the nearer to the moon, the more shines through. What lies between a place and the moon takes light away
    const float d = sky(p, n.winds[0]), cover = smoothstep(n.cloud.x, n.cloud.y, d);
    float between = 0.0;
    for (int i = 1; i <= 4; i++) {
        const float s = float(i) * float(i) * 6.5;
        between += max(0.0, sky(p + way * min(s, r), n.winds[0]) - n.cloud.x) * (0.55 + 0.15 * float(i));
    }
    const float through = exp(-between * n.cloud.w);
    const float near = exp(-r / 190.0), lit = 0.10 + n.cloudDark.w * near + n.cloudLight.w * exp(-r / 640.0);
    const float edge = cover * (1.0 - cover) * 4.0;     // thin edges shine
    const vec3 light = mix(n.cloudDark.rgb, n.cloudLight.rgb, clamp(lit * (0.45 + 0.85 * through), 0.0, 1.0)) * (0.35 + lit) * (0.50 + 0.95 * through + 0.45 * edge * near);
    const float a = cover * (n.cloud.z - 0.46 * clamp(1.15 - r / n.moon.z * 0.8, 0.0, 1.0));
    const float halo = exp(-r / 120.0) * 0.55 + exp(-r / 520.0) * 0.36;
    const float veil = smoothstep(0.34, 0.66, sky(p * vec2(1.0, 1.3) + vec2(900.0, 300.0), n.winds[1]));
    clouds = vec4(light * a + n.veil.rgb * (n.veil.w * veil * (1.0 + 2.0 * halo)), a);
    // the mist: large shapes that push each other, small ones above them
    // Lower down it is nearer: a plane that one looks over, and higher up a wall of haze
    const float away = 650.0 / (max(p.y, 590.0) - 430.0), plane = 0.62 * smoothstep(590.0, 760.0, p.y);
    const vec2 s = mix(p, vec2(960.0 + (p.x - 960.0) * away, 1080.0 - 420.0 * (away - 1.0)), plane);
    const vec4 slow = texture(noise, p * vec2(0.0002, 0.0005) + n.winds[2].zw);
    const float large = texture(noise, mix(p, s, 0.6) * vec2(0.0002625, 0.0009375) + slow.x * vec2(0.225, 0.125) + n.winds[2].xy).y;
    const float small = texture(noise, s * vec2(0.000525, 0.001625) + slow.y * vec2(-0.125, 0.06) + n.winds[3].xy).w;
    float warm = 0.0;
    vec4 far = vec4(0.0);
    for (int i = 0; i < 16; i++) {
        const vec4 l = n.lights[i];
        if (l.z <= 0.0) continue;
        const float q = length(p - l.xy), k = (0.45 + 0.75 * l.z) * min(1.0, l.z * 8.0);
        const float air = k * (n.halo.x * exp(-q / 60.0) + n.halo.y * exp(-q / 210.0)), on = k * (n.halo.z * exp(-q / 62.0) + n.halo.w * exp(-q / 170.0));
        far += l.w > 0.5 ? vec4(0.0, air, 0.0, on) : vec4(air, 0.0, on, 0.0);
        warm += (0.4 + l.z) * min(1.0, l.z * 8.0) * exp(-length((p - l.xy) * vec2(1.0, 0.8)) / 190.0);
    }
    mist = vec4(large, small, warm, slow.z);
    reach = far;
}
};
#undef texture
fragment Out nightFieldsFragment(In in [[stage_in]], constant Night &n [[buffer(0)]], texture2d<float> noise [[texture(0)]], sampler noiseS [[sampler(0)]])
{
    Shader s = {n, noise, noiseS, in.position, in.uv};
    s.run();
    return {s.clouds, s.mist, s.reach};
}
)";
static const char *const NIGHT_SCENE_FRAG_METAL = R"(
#include <metal_stdlib>
using namespace metal;
#define vec2 float2
#define vec3 float3
#define vec4 float4
#define uvec2 uint2
struct Night {
    vec4 size;                                          // of this target: width, height; how much of the scene's measure (1080 lines) a pixel is; where its left edge lies in it
    vec4 state;                                         // town, calm, number of the picture (for the grain), width of the scene
    vec4 pass;                                          // what differs between passes with the same program
    vec4 moon;                                          // x, y, radius, brightness
    vec4 glow;                                          // x, y, strength, width
    vec4 winds[4];                                      // how far each layer of the noise has wandered: clouds, their warp; veil, its warp; mist, its warp; small mist, -
    vec4 skyTop, skyBelow, skyHalo;                     // colours; w of skyHalo: how strong
    vec4 cloud;                                         // thinnest and thickest, cover, shadow in itself
    vec4 cloudDark, cloudLight, veil;                   // colours; w: light near the moon, far from it, strength
    vec4 moonColor, star;                               // colours; w of star: how bright
    vec4 town;                                          // colourfulness, brightness, contrast, how much is lost in the distance
    vec4 townTint, townFar, rim;                        // colours; w of rim: strength
    vec4 torch, lamp;                                   // colours
    vec4 halo;                                          // of a light in the air: near, far; on what stands near it: near, far
    vec4 mist;                                          // strength, where its sea begins and is full (lines), light in it
    vec4 mistDark, mistLight, mistWarm;                 // colours; w of mistWarm: how strong
    vec4 flame;                                         // colour that the game's own flames are multiplied by, brightness they are seen from
    vec4 calm;                                          // colour of the dark side, strength
    vec4 bloom;                                         // brightness it begins and is full at, the most that one point gives, strength
    vec4 lens;                                          // brightness of the whole, darker corners, grain, -
    vec4 lights[16];                                    // x, y, strength, 1: a lamp
};
struct In { float4 position [[position]]; vec2 uv; };
struct Out { vec4 result [[color(0)]]; };
#define texture(t, at) t.sample(t##S, at)
#define gl_VertexIndex int(vertexNumber)
#define gl_Position position
#define gl_FragCoord position
struct Shader {
constant Night &n;
texture2d<float> color; sampler colorS;
texture2d<float> depth; sampler depthS;
texture2d<float> clouds; sampler cloudsS;
texture2d<float> mist; sampler mistS;
texture2d<float> reach; sampler reachS;
texture2d<float> moon; sampler moonS;
float4 position;
vec2 uv;
vec4 result;
float random(uint x, uint y, uint s)
{
    uint h = x * 374761393u + y * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xFFFFFFu) / 16777216.0;
}
float bright(vec3 c) { return dot(c, vec3(0.25, 0.65, 0.10)); }
vec3 even(vec3 c) { return pow(c, vec3(2.2)); }
float empty(vec2 at) { return texture(depth, at).x * 65536.0 < 1.0 ? 1.0 : 0.0; }
float stars(vec2 p, float wide, uint s, float from, float size)     // one in some squares
{
    const vec2 q = p / wide + 64.0, c = floor(q);
    const uint x = uint(c.x), y = uint(c.y);
    if (random(x, y, 3u + s) < from) return 0.0;
    const vec2 at = (c + 0.2 + 0.6 * vec2(random(x, y, 5u + s), random(x, y, 7u + s)) - 64.0) * wide;
    const float real = max(size, 0.75 * n.size.z), d = length(p - at) / real;
    const float twinkle = 0.78 + 0.22 * sin(n.pass.y * (0.5 + 1.6 * random(x, y, 11u + s)) + 6.283 * random(x, y, 13u + s));
    return exp(-d * d) * pow(random(x, y, 9u + s), 4.0) * twinkle * (size * size) / (real * real);
}
// The lantern light beside the menu: a point, its light, and a little that falls on the words to its right
vec3 small(float d, float wide)
{
    return vec3(1.0, 0.52, 0.17) * (0.55 * exp(-d / 17.0) + 3.2 * exp(-d * d / 17.0) + 0.07 * exp(-wide / 46.0)) + vec3(1.0, 0.871, 0.578) * (2.4 * exp(-d * d / 6.0));
}
// Mist over something: f, how far away it is (1: as far as one sees), base, how deep a place stands in the sea of mist
float thick(float y, float f, float deep, vec4 m)
{
    const float h = smoothstep(560.0, 1010.0, y);
    float a = h * (0.18 + 1.25 * m.x) * (0.30 + 0.95 * f) + smoothstep(n.mist.y, 1080.0, y) * 0.30 * m.y;
    a = clamp(a * 0.92 + smoothstep(n.mist.y + 60.0, n.mist.z, y) * (0.34 + 0.42 * m.x) * (0.55 + 0.45 * f), 0.0, 0.97);
    a = max(a, f * 0.72 * smoothstep(690.0, 800.0, y));   // the crude things far below
    a = max(a, 0.97 * smoothstep(730.0, 925.0, y));       // nothing has feet
    return max(a, deep * clamp(0.80 + 0.30 * m.x, 0.0, 1.0)) * n.mist.x;
}
void run()
{
    const vec2 p = vec2(uv.x * n.state.w + n.size.w, uv.y * 1080.0);
    const vec2 toMoon = n.moon.xy - p;
    const float r = length(toMoon), fy = p.y / 1080.0, halo = exp(-r / 120.0) * 0.55 + exp(-r / 520.0) * 0.36;
    const vec4 cloud = texture(clouds, uv), m = texture(mist, uv), lights = texture(reach, uv);

    // the sky, behind everything
    vec3 sky = mix(n.skyTop.rgb, n.skyBelow.rgb, pow(clamp(fy * 1.55, 0.0, 1.0), 1.5)) + n.skyHalo.rgb * (halo * n.skyHalo.w);
    const float clear = (1.0 - clamp(cloud.a * 1.2, 0.0, 1.0)) * (1.0 - clamp(halo * 1.6, 0.0, 1.0)) * clamp(1.35 - fy * 2.4, 0.0, 1.0);
    if (clear > 0.0)
        sky += n.star.rgb * (clear * n.star.w * (1.7 * stars(p, 23.0, 0u, 0.86, 1.05) + 0.5 * stars(p, 9.0, 1u, 0.93, 0.7)));
    if (r < n.moon.z + 2.0 * n.size.z) {
        const vec2 q = -toMoon / n.moon.z;
        const float inside = clamp((n.moon.z - r) / n.size.z + 0.5, 0.0, 1.0);
        sky = mix(sky, n.moonColor.rgb * (n.moon.w * texture(moon, q / 1.04 * 0.5 + 0.5).x), inside);
    }
    sky = sky * (1.0 - cloud.a) + cloud.rgb;

    // the game's picture: dim and flat as it is, it gets more contrast, and the moon behind it
    const vec3 own = even(texture(color, uv).rgb);
    const float z = texture(depth, uv).x * 65536.0, nothing = z < 1.0 ? 1.0 : 0.0;
    const float f = nothing > 0.5 ? 1.0 : clamp(1.0 - (z - 420.0) / 2300.0, 0.0, 1.0);
    vec3 c = own;
    const float l = bright(c);
    c = max(vec3(0.0), mix(vec3(l), c, n.town.x)) * (n.town.y + n.town.z * l) * n.townTint.rgb;
    c = mix(c, c * 0.55 + n.townFar.rgb, f * n.town.w);
    const vec2 way = toMoon / (r + 1.0) / vec2(n.state.w, 1080.0) * 0.85;
    if (nothing < 0.5) {
        const float open = (empty(uv + way) + empty(uv + way * 2.0) + empty(uv + way * 3.0)) / 3.0;
        c += n.rim.rgb * (open * n.rim.w * (0.25 + 1.2 * exp(-r / 420.0)) * (1.0 - 0.85 * smoothstep(0.25, 0.75, f)) * (1.0 - 0.9 * smoothstep(600.0, 760.0, p.y)));
    }
    // What burns in the game's picture is laid over the sky again; it was drawn there without any depth
    const float rest = step(abs(p.x - 1712.0), 34.0) * step(abs(p.y - 711.0), 24.0);
    const float paper = (1.0 - nothing) * smoothstep(600.0, 625.0, p.y) * smoothstep(0.16, 0.30, l) * smoothstep(0.10, 0.25, own.r - own.b);
    const float burns = max(smoothstep(0.03, 0.16, own.r - own.b * 1.1), smoothstep(0.45, 0.75, l)) * (1.0 - rest) * (1.0 - paper);
    const vec3 fire = own * n.flame.rgb * (burns * (nothing > 0.5 ? 1.0 : smoothstep(0.35, 0.8, own.r)) * mix(0.6, 1.0, smoothstep(0.02, 0.06, l)));
    c += fire;
    const vec3 torch = n.torch.rgb, lamp = n.lamp.rgb;
    c += torch * lights.z * c * vec3(1.0, 0.86, 1.0) + lamp * lights.w * c * vec3(1.0, 0.86, 1.0);
    c = mix(c, own * vec3(1.9, 1.02, 0.45), paper * (1.0 - rest));
    c = mix(c, vec3(0.006, 0.014, 0.012), rest * smoothstep(0.05, 0.12, l));      // (half hidden by the tree it looks like a fault)
    const float shines = bright(c);                     // what shines itself keeps its drawing
    if (shines > 0.9) c *= (0.9 + (shines - 0.9) * 0.22) / shines;
    const vec3 air = torch * lights.x + lamp * lights.y;

    // it comes out of the mist: the near things first, in shreds
    const float comes = n.state.x > 0.0 ? 0.30 + 0.70 * n.state.x : 0.0, shown = smoothstep(0.0, 0.38, comes * 1.38 - clamp((0.45 * m.x + 0.35 * m.w + 0.20 * f - 0.28) * 1.9, 0.0, 1.0));
    // and the mist over both, each at its distance
    const float below = smoothstep(560.0, 740.0, p.y);
    const float deep = nothing > 0.5 ? 0.0 : smoothstep(1300.0, 1650.0, z) * below;
    const vec2 under = (p - vec2(n.moon.x, 820.0)) * vec2(0.8, 1.25);
    vec3 glow = mix(n.mistDark.rgb, n.mistLight.rgb, n.mist.w * exp(-length(under) / 560.0) + 0.12) + n.mistWarm.rgb * (n.mistWarm.w * m.z);
    glow *= 0.50 + 0.36 * smoothstep(0.10, 0.90, m.y) + 0.10 * (m.x - 0.45);
    const float behind = thick(p.y, 1.0, 0.0, m);
    vec3 all = mix(sky + air, glow, behind);
    if (comes > 0.0) {
        float over = nothing > 0.5 ? behind : thick(p.y, f, deep, m);
        over = max(over, (1.0 - shown) * 0.9);
        const vec3 there = mix((nothing > 0.5 ? sky + fire : c) + air, mix(all, glow, nothing > 0.5 ? over : max(deep, over * below)), over);
        all = mix(all, there, shown * (1.0 - deep));          // (what stands close in front of the town is mist altogether)
    }

    // the calm side, where the menu is written, and the small light beside the chosen line
    const float side = (1.0 - smoothstep(120.0, 980.0, uv.x * 1920.0)) * n.calm.w * n.state.y;
    all = mix(all, all * 0.34 + n.calm.rgb, side);
    const vec2 g = p - n.glow.xy;
    const float d = length(g), wide = length(g * vec2(g.x > 0.0 ? 0.45 : 1.0, 1.0));
    all += small(d, wide) * n.glow.z;
    result = vec4(max(all, vec3(0.0)), 1.0);
}
};
#undef texture
fragment Out nightSceneFragment(In in [[stage_in]], constant Night &n [[buffer(0)]], texture2d<float> color [[texture(0)]], sampler colorS [[sampler(0)]], texture2d<float> depth [[texture(1)]], sampler depthS [[sampler(1)]], texture2d<float> clouds [[texture(2)]], sampler cloudsS [[sampler(2)]], texture2d<float> mist [[texture(3)]], sampler mistS [[sampler(3)]], texture2d<float> reach [[texture(4)]], sampler reachS [[sampler(4)]], texture2d<float> moon [[texture(5)]], sampler moonS [[sampler(5)]])
{
    Shader s = {n, color, colorS, depth, depthS, clouds, cloudsS, mist, mistS, reach, reachS, moon, moonS, in.position, in.uv};
    s.run();
    return {s.result};
}
)";
static const char *const NIGHT_DOT_VERT_METAL = R"(
#include <metal_stdlib>
using namespace metal;
#define vec2 float2
#define vec3 float3
#define vec4 float4
#define uvec2 uint2
struct Dots {
    vec4 scale;                                         // from the scene's measure to the target: x + y * place; w: how many
    vec4 places[120];                                   // x, y, radius, how near (as the game's depths; 0: in front of everything)
    vec4 colors[120];
};
struct Out { float4 position [[position]]; vec2 at; vec4 light; vec2 uv; };
#define texture(t, at) t.sample(t##S, at)
#define gl_VertexIndex int(vertexNumber)
#define gl_Position position
#define gl_FragCoord position
struct Shader {
constant Dots &d;
uint vertexNumber;
float4 position;
vec2 at;
vec4 light;
vec2 uv;
void run()
{
    const int i = gl_VertexIndex / 6, k = gl_VertexIndex % 6;
    const vec2 c = vec2(k == 1 || k == 2 || k == 4 ? 1.0 : -1.0, k == 2 || k == 4 || k == 5 ? 1.0 : -1.0);
    const vec4 q = d.places[i];
    const vec2 p = vec2((q.x + c.x * q.z * 7.0) * d.scale.x + d.scale.y, (q.y + c.y * q.z * 7.0) * d.scale.z);
    gl_Position = vec4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    at = c * 7.0;
    uv = p;
    light = vec4(d.colors[i].rgb, q.w);
}
};
#undef texture
vertex Out nightDotVertex(uint vertexNumber [[vertex_id]], constant Dots &d [[buffer(0)]])
{
    Shader s = {d, vertexNumber};
    s.run();
    return {s.position, s.at, s.light, s.uv};
}
)";
static const char *const NIGHT_DOT_FRAG_METAL = R"(
#include <metal_stdlib>
using namespace metal;
#define vec2 float2
#define vec3 float3
#define vec4 float4
#define uvec2 uint2
struct Night {
    vec4 size;                                          // of this target: width, height; how much of the scene's measure (1080 lines) a pixel is; where its left edge lies in it
    vec4 state;                                         // town, calm, number of the picture (for the grain), width of the scene
    vec4 pass;                                          // what differs between passes with the same program
    vec4 moon;                                          // x, y, radius, brightness
    vec4 glow;                                          // x, y, strength, width
    vec4 winds[4];                                      // how far each layer of the noise has wandered: clouds, their warp; veil, its warp; mist, its warp; small mist, -
    vec4 skyTop, skyBelow, skyHalo;                     // colours; w of skyHalo: how strong
    vec4 cloud;                                         // thinnest and thickest, cover, shadow in itself
    vec4 cloudDark, cloudLight, veil;                   // colours; w: light near the moon, far from it, strength
    vec4 moonColor, star;                               // colours; w of star: how bright
    vec4 town;                                          // colourfulness, brightness, contrast, how much is lost in the distance
    vec4 townTint, townFar, rim;                        // colours; w of rim: strength
    vec4 torch, lamp;                                   // colours
    vec4 halo;                                          // of a light in the air: near, far; on what stands near it: near, far
    vec4 mist;                                          // strength, where its sea begins and is full (lines), light in it
    vec4 mistDark, mistLight, mistWarm;                 // colours; w of mistWarm: how strong
    vec4 flame;                                         // colour that the game's own flames are multiplied by, brightness they are seen from
    vec4 calm;                                          // colour of the dark side, strength
    vec4 bloom;                                         // brightness it begins and is full at, the most that one point gives, strength
    vec4 lens;                                          // brightness of the whole, darker corners, grain, -
    vec4 lights[16];                                    // x, y, strength, 1: a lamp
};
struct In { float4 position [[position]]; vec2 at; vec4 light; vec2 uv; };
struct Out { vec4 result [[color(0)]]; };
#define texture(t, at) t.sample(t##S, at)
#define gl_VertexIndex int(vertexNumber)
#define gl_Position position
#define gl_FragCoord position
struct Shader {
constant Night &n;
texture2d<float> depth; sampler depthS;
float4 position;
vec2 at;
vec4 light;
vec2 uv;
vec4 result;
void run()
{
    const float r = length(at), z = texture(depth, uv).x * 65536.0;
    const float seen = light.w > 0.0 ? 1.0 - smoothstep(light.w, light.w + 120.0, z) * n.state.x : 1.0;
    result = vec4(light.rgb * (seen * max(0.0, exp(-r * r) * 2.4 + 0.10 * exp(-r * 0.8) - 0.0004)), 0.0);
}
};
#undef texture
fragment Out nightDotFragment(In in [[stage_in]], constant Night &n [[buffer(0)]], texture2d<float> depth [[texture(0)]], sampler depthS [[sampler(0)]])
{
    Shader s = {n, depth, depthS, in.position, in.at, in.light, in.uv};
    s.run();
    return {s.result};
}
)";
static const char *const NIGHT_BLOOM_FRAG_METAL = R"(
#include <metal_stdlib>
using namespace metal;
#define vec2 float2
#define vec3 float3
#define vec4 float4
#define uvec2 uint2
struct Night {
    vec4 size;                                          // of this target: width, height; how much of the scene's measure (1080 lines) a pixel is; where its left edge lies in it
    vec4 state;                                         // town, calm, number of the picture (for the grain), width of the scene
    vec4 pass;                                          // what differs between passes with the same program
    vec4 moon;                                          // x, y, radius, brightness
    vec4 glow;                                          // x, y, strength, width
    vec4 winds[4];                                      // how far each layer of the noise has wandered: clouds, their warp; veil, its warp; mist, its warp; small mist, -
    vec4 skyTop, skyBelow, skyHalo;                     // colours; w of skyHalo: how strong
    vec4 cloud;                                         // thinnest and thickest, cover, shadow in itself
    vec4 cloudDark, cloudLight, veil;                   // colours; w: light near the moon, far from it, strength
    vec4 moonColor, star;                               // colours; w of star: how bright
    vec4 town;                                          // colourfulness, brightness, contrast, how much is lost in the distance
    vec4 townTint, townFar, rim;                        // colours; w of rim: strength
    vec4 torch, lamp;                                   // colours
    vec4 halo;                                          // of a light in the air: near, far; on what stands near it: near, far
    vec4 mist;                                          // strength, where its sea begins and is full (lines), light in it
    vec4 mistDark, mistLight, mistWarm;                 // colours; w of mistWarm: how strong
    vec4 flame;                                         // colour that the game's own flames are multiplied by, brightness they are seen from
    vec4 calm;                                          // colour of the dark side, strength
    vec4 bloom;                                         // brightness it begins and is full at, the most that one point gives, strength
    vec4 lens;                                          // brightness of the whole, darker corners, grain, -
    vec4 lights[16];                                    // x, y, strength, 1: a lamp
};
struct In { float4 position [[position]]; vec2 uv; };
struct Out { vec4 result [[color(0)]]; };
#define texture(t, at) t.sample(t##S, at)
#define gl_VertexIndex int(vertexNumber)
#define gl_Position position
#define gl_FragCoord position
struct Shader {
constant Night &n;
texture2d<float> from; sampler fromS;
texture2d<float> more; sampler moreS;
float4 position;
vec2 uv;
vec4 result;
float bright(vec3 c) { return dot(c, vec3(0.25, 0.65, 0.10)); }
vec3 shining(vec3 c)
{
    const float l = bright(c);
    c *= smoothstep(n.bloom.x, n.bloom.y, l);
    return c * min(1.0, n.bloom.z / max(bright(c), 0.001));
}
void run()
{
    vec3 all = vec3(0.0);
    float weights = 0.0;
    if (n.pass.x < 1.5) {
        // four by four, over twice the width of a pixel of this target, so that nothing small slips through or jumps
        for (int y = 0; y < 4; y++)
            for (int x = 0; x < 4; x++) {
                const vec2 o = (vec2(float(x), float(y)) - 1.5) * 0.5;
                vec3 c = texture(from, uv + o / n.size.xy).rgb;
                float w = (1.0 - abs(o.x) * 0.8) * (1.0 - abs(o.y) * 0.8);
                if (n.pass.x < 0.5) c = shining(c), w /= 1.0 + 0.5 * bright(c);
                all += c * w, weights += w;
            }
        result = vec4(all / weights, 1.0);
        return;
    }
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++) {
            const float w = (x == 0 ? 2.0 : 1.0) * (y == 0 ? 2.0 : 1.0) / 16.0;
            all += texture(more, uv + vec2(float(x), float(y)) * 2.0 / n.size.xy).rgb * w;
        }
    result = vec4(all * n.pass.z + texture(from, uv).rgb * n.pass.y, 1.0);
}
};
#undef texture
fragment Out nightBloomFragment(In in [[stage_in]], constant Night &n [[buffer(0)]], texture2d<float> from [[texture(0)]], sampler fromS [[sampler(0)]], texture2d<float> more [[texture(1)]], sampler moreS [[sampler(1)]])
{
    Shader s = {n, from, fromS, more, moreS, in.position, in.uv};
    s.run();
    return {s.result};
}
)";
static const char *const NIGHT_SHOW_FRAG_METAL = R"(
#include <metal_stdlib>
using namespace metal;
#define vec2 float2
#define vec3 float3
#define vec4 float4
#define uvec2 uint2
struct Night {
    vec4 size;                                          // of this target: width, height; how much of the scene's measure (1080 lines) a pixel is; where its left edge lies in it
    vec4 state;                                         // town, calm, number of the picture (for the grain), width of the scene
    vec4 pass;                                          // what differs between passes with the same program
    vec4 moon;                                          // x, y, radius, brightness
    vec4 glow;                                          // x, y, strength, width
    vec4 winds[4];                                      // how far each layer of the noise has wandered: clouds, their warp; veil, its warp; mist, its warp; small mist, -
    vec4 skyTop, skyBelow, skyHalo;                     // colours; w of skyHalo: how strong
    vec4 cloud;                                         // thinnest and thickest, cover, shadow in itself
    vec4 cloudDark, cloudLight, veil;                   // colours; w: light near the moon, far from it, strength
    vec4 moonColor, star;                               // colours; w of star: how bright
    vec4 town;                                          // colourfulness, brightness, contrast, how much is lost in the distance
    vec4 townTint, townFar, rim;                        // colours; w of rim: strength
    vec4 torch, lamp;                                   // colours
    vec4 halo;                                          // of a light in the air: near, far; on what stands near it: near, far
    vec4 mist;                                          // strength, where its sea begins and is full (lines), light in it
    vec4 mistDark, mistLight, mistWarm;                 // colours; w of mistWarm: how strong
    vec4 flame;                                         // colour that the game's own flames are multiplied by, brightness they are seen from
    vec4 calm;                                          // colour of the dark side, strength
    vec4 bloom;                                         // brightness it begins and is full at, the most that one point gives, strength
    vec4 lens;                                          // brightness of the whole, darker corners, grain, -
    vec4 lights[16];                                    // x, y, strength, 1: a lamp
};
struct In { float4 position [[position]]; vec2 uv; };
struct Out { vec4 result [[color(0)]]; };
#define texture(t, at) t.sample(t##S, at)
#define gl_VertexIndex int(vertexNumber)
#define gl_Position position
#define gl_FragCoord position
struct Shader {
constant Night &n;
texture2d<float> scene; sampler sceneS;
texture2d<float> bloom; sampler bloomS;
float4 position;
vec2 uv;
vec4 result;
vec3 curve(vec3 x)
{
    x *= n.lens.x;
    return clamp(x * (2.51 * x + 0.03) / (x * (2.43 * x + 0.59) + 0.14), vec3(0.0), vec3(1.0));
}
vec3 seen(vec2 at) { return sqrt(curve(texture(scene, at).rgb)); }         // evenly, as the eye has it
float bright(vec3 c) { return dot(c, vec3(0.30, 0.59, 0.11)); }
float random(uint x, uint y, uint s)
{
    uint h = x * 374761393u + y * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xFFFFFFu) / 16777216.0;
}
void run()
{
    // The game draws hard edges: along them the picture is mixed a little
    const vec2 px = 1.0 / n.size.xy;
    vec3 c = texture(scene, uv).rgb;
    const float a = bright(seen(uv + px * vec2(-0.5, -0.5))), b = bright(seen(uv + px * vec2(0.5, -0.5))), e = bright(seen(uv + px * vec2(-0.5, 0.5))), f = bright(seen(uv + px * vec2(0.5, 0.5)));
    const float least = min(min(a, b), min(e, f)), most = max(max(a, b), max(e, f));
    const float edge = smoothstep(0.02, 0.08, most - least - 0.05 * most);      // gradually: a limit would make single points flicker
    if (edge > 0.0) {
        vec2 way = vec2((e + f) - (a + b), (a + e) - (b + f));
        way = clamp(way / (min(abs(way.x), abs(way.y)) + 0.03 * (a + b + e + f) + 0.008), vec2(-6.0), vec2(6.0)) * px;
        const vec3 two = 0.5 * (texture(scene, uv - way / 6.0).rgb + texture(scene, uv + way / 6.0).rgb);
        const vec3 four = 0.5 * two + 0.25 * (texture(scene, uv - way * 0.5).rgb + texture(scene, uv + way * 0.5).rgb);
        const float l = bright(sqrt(curve(four)));
        c = mix(c, mix(four, two, smoothstep(0.0, 0.06, max(least - l, l - most))), edge);
    }
    c += texture(bloom, uv).rgb * n.bloom.w;
    const vec2 v = vec2((uv.x - 0.56) * min(1.0, n.state.w / 1920.0), (uv.y - 0.5) * 0.9);
    c *= 1.10 - n.lens.y * pow(length(v), 1.9);
    c = pow(curve(max(c, vec3(0.0))), vec3(1.0 / 2.2));
    const uint x = uint(gl_FragCoord.x), y = uint(gl_FragCoord.y), s = uint(n.state.z);
    c += (random(x, y, s) + random(x, y, s + 7919u) - 1.0) * n.lens.z;
    result = vec4(clamp(c, vec3(0.0), vec3(1.0)), 1.0);
}
};
#undef texture
fragment Out nightShowFragment(In in [[stage_in]], constant Night &n [[buffer(0)]], texture2d<float> scene [[texture(0)]], sampler sceneS [[sampler(0)]], texture2d<float> bloom [[texture(1)]], sampler bloomS [[sampler(1)]])
{
    Shader s = {n, scene, sceneS, bloom, bloomS, in.position, in.uv};
    s.run();
    return {s.result};
}
)";
