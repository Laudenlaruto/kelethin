// The finished picture on its way to the screen. The same as showVertex in shaders_metal.h: a change belongs into both, and shaders.py makes shaders_spirv.h from this one
#version 450
layout(set = 1, binding = 0, std140) uniform Look { vec4 color, view; } l;      // view: the part of the target that the picture fills
layout(location = 0) out vec2 uv;
void main()
{
    const vec2 c = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    gl_Position = vec4((c * 2 - 1) * l.view.xy * vec2(1, -1), 0, 1);
    uv = c;
}
