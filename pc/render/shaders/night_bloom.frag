// Light that spreads in the lens of the night: made smaller step by step (pass.x 0: the first time, only what is bright; 1: again), then larger again, sizes added (2)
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
layout(set = 2, binding = 0) uniform sampler2D from;    
layout(set = 2, binding = 1) uniform sampler2D more;    // the larger sizes, already together; half as many pixels
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 result;
float bright(vec3 c) { return dot(c, vec3(0.25, 0.65, 0.10)); }
vec3 shining(vec3 c)
{
    const float l = bright(c);
    c *= smoothstep(n.bloom.x, n.bloom.y, l);
    return c * min(1.0, n.bloom.z / max(bright(c), 0.001));
}
void main()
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
