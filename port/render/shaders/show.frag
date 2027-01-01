// The finished picture on its way to the screen. The same as showFragment in shaders_metal.h: a change belongs into both, and shaders.py makes shaders_spirv.h from this one
#version 450
layout(set = 3, binding = 0, std140) uniform Look { vec4 color, view; } l;
layout(set = 2, binding = 0) uniform sampler2D t;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 result;
void main()
{
    const vec4 c = texture(t, uv);
    result = vec4(clamp(c.rgb * l.color.rgb, 0, 1), l.view.z > 0 ? c.a : l.color.a);    // view.z: with its own transparency
}
