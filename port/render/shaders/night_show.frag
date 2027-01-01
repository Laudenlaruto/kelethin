// The night of the start screen, as a screen can show it: smooth edges, the spread light, darker corners, a film's curve and its grain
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
layout(set = 2, binding = 0) uniform sampler2D scene;
layout(set = 2, binding = 1) uniform sampler2D bloom;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 result;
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
void main()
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
