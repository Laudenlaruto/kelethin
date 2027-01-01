// What the game draws. The same as drawFragment in shaders_metal.h: a change belongs into both, and shaders.py makes shaders_spirv.h from this one
#version 450
#ifndef PART
#define PART centroid          // the part of the pixel that the triangle covers. draw_each.frag is this text with "sample": every measuring point on its own, for textures with holes
#endif
layout(set = 3, binding = 0, std140) uniform State {
    vec4 source, target;                                // the factors of the colour and of what is there: x + y * alpha
    vec4 size;                                          // 1 / size, 1: there is a texture, highlight added
    vec4 alpha;                                         // texture's alpha counts, test (0 none, 1 less, 2 greater), its limit, -
    vec4 region;                                        // u and v stay between these, when z > x
} s;
layout(set = 2, binding = 0) uniform sampler2D t;
layout(location = 0) noperspective PART in vec4 colorIn;
layout(location = 1) noperspective PART in vec3 stq;
layout(location = 0) out vec4 result;
void main()
{
    const float full = 255.0 / 128.0;                   // 128 is 1 on the PS2
    vec3 color = colorIn.rgb;
    float a = colorIn.a * full;
    if (s.size.z > 0) {
        vec2 uv = stq.xy / stq.z * s.size.xy;
        if (s.region.z > s.region.x) uv = clamp(uv, s.region.xy, s.region.zw);
        const vec4 c = texture(t, uv);
        color = clamp(c.rgb * color * full + s.size.w * colorIn.a, 0, 1);
        if (s.alpha.x > 0) a = s.size.w > 0 ? c.a * full : c.a * full * a;
    }
    if (s.alpha.y == 1 && a * 128 >= s.alpha.z - 0.5) discard;
    if (s.alpha.y == 2 && a * 128 <= s.alpha.z + 0.5) discard;
    result = vec4(color * clamp(s.source.x + s.source.y * a, 0, 1), clamp(s.target.x + s.target.y * a, 0, 1));
}
