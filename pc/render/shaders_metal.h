// The renderer's shaders for Metal. Those for Vulkan say the same in GLSL (shaders/*, compiled by shaders.py): a change belongs into both.
#pragma once
static const char *const DRAW_METAL = R"(
#include <metal_stdlib>
using namespace metal;
struct Place { float4 scale, time; };                   // clip = position * scale.xy + scale.zw; time.x: 0 the picture before, 1 this one
struct In { float3 position [[attribute(0)]]; float4 color [[attribute(1)]]; float3 stq [[attribute(2)]]; float3 before [[attribute(3)]]; float3 stqBefore [[attribute(4)]]; };
struct Out { float4 position [[position]]; float4 color [[center_no_perspective]]; float3 stq [[center_no_perspective]]; };
vertex Out drawVertex(In in [[stage_in]], constant Place &p [[buffer(0)]])
{
    Out o;
    const float3 at = mix(in.before, in.position, p.time.x);
    o.position = float4(at.xy * p.scale.xy + p.scale.zw, at.z, 1);
    o.color = in.color;
    o.stq = mix(in.stqBefore, in.stq, p.time.x);
    return o;
}
struct State {
    float4 source, target;                              // the factors of the colour and of what is there: x + y * alpha
    float4 texture;                                     // 1 / size, 1: there is one, highlight added
    float4 alpha;                                       // texture's alpha counts, test (0 none, 1 less, 2 greater), its limit, -
    float4 region;                                      // u and v stay between these, when z > x
};
static float4 shade(float4 colorIn, float3 stq, constant State &s, texture2d<float> t, sampler m)
{
    const float full = 255.0 / 128.0;                   // 128 is 1 on the PS2
    float3 color = colorIn.rgb;
    float a = colorIn.a * full;
    if (s.texture.z > 0) {
        float2 uv = stq.xy / stq.z * s.texture.xy;
        if (s.region.z > s.region.x) uv = clamp(uv, s.region.xy, s.region.zw);
        float4 c = t.sample(m, uv);
        color = saturate(c.rgb * color * full + s.texture.w * colorIn.a);
        if (s.alpha.x > 0) a = s.texture.w > 0 ? c.a * full : c.a * full * a;
    }
    if (s.alpha.y == 1 && a * 128 >= s.alpha.z - 0.5) discard_fragment();
    if (s.alpha.y == 2 && a * 128 <= s.alpha.z + 0.5) discard_fragment();
    return float4(color * saturate(s.source.x + s.source.y * a), saturate(s.target.x + s.target.y * a));
}
// where a triangle covers a part of a pixel only, its colour comes from that part; with one measuring point in a pixel that is the middle
struct Part { float4 position [[position]]; float4 color [[centroid_no_perspective]]; float3 stq [[centroid_no_perspective]]; };
fragment float4 drawFragment(Part in [[stage_in]], constant State &s [[buffer(0)]], texture2d<float> t [[texture(0)]], sampler m [[sampler(0)]]) { return shade(in.color, in.stq, s, t, m); }
// every measuring point on its own, for textures with holes
struct Each { float4 position [[position]]; float4 color [[sample_no_perspective]]; float3 stq [[sample_no_perspective]]; };
fragment float4 drawEachFragment(Each in [[stage_in]], constant State &s [[buffer(0)]], texture2d<float> t [[texture(0)]], sampler m [[sampler(0)]]) { return shade(in.color, in.stq, s, t, m); }
)";
static const char *const SHOW_METAL = R"(
#include <metal_stdlib>
using namespace metal;
struct Out { float4 position [[position]]; float2 uv; };
struct Look { float4 color; float4 view; };             // view: the part of the target that the picture fills
vertex Out showVertex(uint n [[vertex_id]], constant Look &l [[buffer(0)]])
{
    float2 c = float2(n & 1, n >> 1);
    Out o;
    o.position = float4((c * 2 - 1) * l.view.xy * float2(1, -1), 0, 1);
    o.uv = c;
    return o;
}
fragment float4 showFragment(Out in [[stage_in]], constant Look &l [[buffer(0)]], texture2d<float> t [[texture(0)]], sampler m [[sampler(0)]])
{
    const float4 c = t.sample(m, in.uv);
    return float4(saturate(c.rgb * l.color.rgb), l.view.z > 0 ? c.a : l.color.a);       // view.z: with its own transparency
}
)";
