#version 410 core

in vec3 WorldPos;
out vec4 FragColor;

uniform sampler2D equirectangularMap;

const float PI = 3.14159265359;

void main()
{
    vec3 dir = normalize(WorldPos);
    // Fix orientation: flip horizontal axes to match HDR lat-long convention
    dir.x = -dir.x;
    dir.z = -dir.z;
    float theta = atan(dir.z, dir.x);
    float phi = asin(dir.y);
    vec2 uv = vec2(theta / (2.0 * PI) + 0.5, phi / PI + 0.5);
    vec3 color = texture(equirectangularMap, uv).rgb;
    FragColor = vec4(color, 1.0);
}
