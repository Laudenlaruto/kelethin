// The night of the start screen, all that is soft, in a smaller picture: clouds, the shapes of the mist, how far the lights reach. Places are in the scene's measure: 1080 lines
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
layout(set = 2, binding = 0) uniform sampler2D noise;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 clouds;                   // light, and how much of the sky they cover
layout(location = 1) out vec4 mist;                     // large shapes, small ones, how the lights warm it, a slow unevenness
layout(location = 2) out vec4 reach;                    // torches and lamps in the air, torches and lamps on what stands there
float sky(vec2 p, vec4 wind)                            // a field of clouds, stretched, pulled out of shape by another one
{
    const vec2 w = texture(noise, p * vec2(0.0002125, 0.000425) + wind.zw).xy;
    return texture(noise, p * vec2(0.000275, 0.000775) + w * vec2(0.1875, 0.2) + wind.xy).z;
}
void main()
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
