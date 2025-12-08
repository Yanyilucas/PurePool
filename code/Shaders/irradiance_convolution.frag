#version 410 core

in vec3 WorldPos;
out vec4 FragColor;

uniform samplerCube environmentMap;

const float PI = 3.14159265359;

void main()
{
    // The WorldPos is the sample direction
    vec3 normal = normalize(WorldPos);

    // simple brute-force convolution (low sample count)
    vec3 irradiance = vec3(0.0);

    // tangent space calculation from normal
    vec3 up = vec3(0.0, 1.0, 0.0);
    vec3 right = normalize(cross(up, normal));
    up = normalize(cross(normal, right));

    float sampleDelta = 0.025;
    for (float phi = 0.0; phi < 2.0 * PI; phi += sampleDelta)
    {
        for (float theta = 0.0; theta < 0.5 * PI; theta += sampleDelta)
        {
            // spherical to cartesian
            vec3 tangentSample = vec3(sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta));
            // transform to world space sample vector
            vec3 sampleVec =
                tangentSample.x * right + tangentSample.y * up + tangentSample.z * normal;

            irradiance += texture(environmentMap, sampleVec).rgb * cos(theta) * sin(theta) *
                          sampleDelta * sampleDelta;
        }
    }

    irradiance = PI * irradiance;

    FragColor = vec4(irradiance, 1.0);
}
