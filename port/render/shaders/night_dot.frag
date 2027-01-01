// Sparks and fireflies of the night; what stands in front of them hides them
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
layout(set = 2, binding = 0) uniform sampler2D depth;
layout(location = 0) in vec2 at;
layout(location = 1) in vec4 light;
layout(location = 2) in vec2 uv;
layout(location = 0) out vec4 result;
void main()
{
    const float r = length(at), z = texture(depth, uv).x * 65536.0;
    const float seen = light.w > 0.0 ? 1.0 - smoothstep(light.w, light.w + 120.0, z) * n.state.x : 1.0;
    result = vec4(light.rgb * (seen * max(0.0, exp(-r * r) * 2.4 + 0.10 * exp(-r * 0.8) - 0.0004)), 0.0);
}
