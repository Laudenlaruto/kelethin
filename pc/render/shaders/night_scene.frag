// The night of the start screen over the game's finished picture: sky, moon, light and mist, still without the limits of a screen. Places are in the scene's measure: 1080 lines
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
layout(set = 2, binding = 0) uniform sampler2D color;   // the game's picture
layout(set = 2, binding = 1) uniform sampler2D depth;   // 0: nothing but sky; the larger, the nearer
layout(set = 2, binding = 2) uniform sampler2D clouds;
layout(set = 2, binding = 3) uniform sampler2D mist;
layout(set = 2, binding = 4) uniform sampler2D reach;
layout(set = 2, binding = 5) uniform sampler2D moon;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 result;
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
void main()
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
