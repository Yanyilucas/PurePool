#version 410 core
in vec3 vNormal;
in vec3 vWorldPos;
in vec2 vUV;
out vec4 FragColor;

uniform vec3 lightDir;

uniform vec4 baseColorFactor;
uniform float metallicFactor;
uniform float roughnessFactor;

uniform sampler2D baseColorTex;
uniform sampler2D metalRoughTex;
uniform sampler2D normalTex;

uniform int hasBaseColorTex;
uniform int hasMetalRoughTex;
uniform int hasNormalTex;

void main()
{
    vec3 N = normalize(vNormal);
    vec3 L = normalize(-lightDir);

    vec3 baseColor = baseColorFactor.rgb;

    if (hasBaseColorTex == 1)
        baseColor *= texture(baseColorTex, vUV).rgb;

    float metallic = metallicFactor;
    float roughness = roughnessFactor;

    if (hasMetalRoughTex == 1)
    {
        vec3 mr = texture(metalRoughTex, vUV).rgb;
        metallic *= mr.b;
        roughness *= mr.g;
    }

    float NdotL = max(dot(N, L), 0.0);

    vec3 diffuse = baseColor * NdotL;

    FragColor = vec4(diffuse, 1.0);
}