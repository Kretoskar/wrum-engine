#version 330 core
out vec4 FragColor;

in vec3 pos;
in vec3 color;

uniform int contactCount;
uniform vec4 contacts[16];

void main()
{
    // Broaden and fade the contact shadow as a joint lifts off the floor.
    float visibility = 1.0;
    for (int i = 0; i < contactCount; ++i)
    {
        vec3 delta = pos - contacts[i].xyz;
        float radius = contacts[i].w;
        float height = max(-delta.y - radius, 0.0);
        float spread = 1.5 * radius + 0.35 * height;
        float shadow = exp(-dot(delta.xz, delta.xz) / (spread * spread));
        visibility *= 1.0 - 0.65 * shadow * radius / (radius + height);
    }

    vec2 grid = abs(fract(pos.xz * 2.0 + 0.5) - 0.5) / fwidth(pos.xz * 2.0);
    float line = 1.0 - smoothstep(0.0, 1.0, min(grid.x, grid.y));
    float falloff = 1.0 / (1.0 + 0.14 * dot(pos.xz, pos.xz));
    FragColor = vec4(color * (1.0 + 0.18 * line) * visibility * falloff, 1.0);
}
