// What the game draws. The same as drawVertex in shaders_metal.h: a change belongs into both, and shaders.py makes shaders_spirv.h from this one
#version 450
layout(set = 1, binding = 0, std140) uniform Place { vec4 scale, time; } p;     // clip = position * scale.xy + scale.zw; time.x: 0 the picture before, 1 this one
layout(location = 0) in vec3 position;
layout(location = 1) in vec4 color;
layout(location = 2) in vec3 stq;
layout(location = 3) in vec3 before;
layout(location = 4) in vec3 stqBefore;
layout(location = 0) noperspective out vec4 colorOut;
layout(location = 1) noperspective out vec3 stqOut;
void main()
{
    const vec3 at = mix(before, position, p.time.x);
    gl_Position = vec4(at.xy * p.scale.xy + p.scale.zw, at.z, 1);
    colorOut = color;
    stqOut = mix(stqBefore, stq, p.time.x);
}
