// Sparks and fireflies of the night: small lights, each a square with a soft point in it
#version 450
layout(set = 1, binding = 0, std140) uniform Dots {
    vec4 scale;                                         // from the scene's measure to the target: x + y * place; w: how many
    vec4 places[120];                                   // x, y, radius, how near (as the game's depths; 0: in front of everything)
    vec4 colors[120];
} d;
layout(location = 0) out vec2 at;                       // in radii
layout(location = 1) out vec4 light;
layout(location = 2) out vec2 uv;
void main()
{
    const int i = gl_VertexIndex / 6, k = gl_VertexIndex % 6;
    const vec2 c = vec2(k == 1 || k == 2 || k == 4 ? 1.0 : -1.0, k == 2 || k == 4 || k == 5 ? 1.0 : -1.0);
    const vec4 q = d.places[i];
    const vec2 p = vec2((q.x + c.x * q.z * 7.0) * d.scale.x + d.scale.y, (q.y + c.y * q.z * 7.0) * d.scale.z);
    gl_Position = vec4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    at = c * 7.0;
    uv = p;
    light = vec4(d.colors[i].rgb, q.w);
}
