// The night of the start screen: what is made once. Noise that joins its other side (eight cells across), and the moon
#version 450
layout(set = 3, binding = 0, std140) uniform Night {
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
} n;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 result;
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
void main()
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
