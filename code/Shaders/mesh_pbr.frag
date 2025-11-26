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

// KHR_texture_transform for baseColor
uniform int baseColor_hasTransform;
uniform vec2 baseColor_offset;
uniform vec2 baseColor_scale;
uniform float baseColor_rotation;

// KHR_texture_transform for metallicRoughness
uniform int metalRough_hasTransform;
uniform vec2 metalRough_offset;
uniform vec2 metalRough_scale;
uniform float metalRough_rotation;

// 简单的纹理变换：offset + scale + rotation
vec2 ApplyTexTransform(vec2 uv, int hasTransform, vec2 offset, vec2 scale, float rotation)
{
    if (hasTransform == 0)
    {
        return uv;
    }

    // glTF 中 KHR_texture_transform 默认以 (0,0) 为中心旋转
    float s = sin(rotation);
    float c = cos(rotation);
    mat2 R = mat2(c, -s, s, c);

    vec2 t = uv;
    t = R * t;
    t *= scale;
    t += offset;

    return t;
}

void main()
{
    vec3 N = normalize(vNormal);
    vec3 L = normalize(-lightDir);

    vec3 baseColor = baseColorFactor.rgb;
    // baseColor 纹理采样，应用 KHR_texture_transform
    vec2 uvBase = ApplyTexTransform(
        vUV, baseColor_hasTransform, baseColor_offset, baseColor_scale, baseColor_rotation);

    if (hasBaseColorTex == 1)
    {
        baseColor *= texture(baseColorTex, uvBase).rgb;
    }

    float metallic = metallicFactor;
    float roughness = roughnessFactor;

    // metallic-roughness 纹理采样，同样应用 transform
    vec2 uvMR = ApplyTexTransform(
        vUV, metalRough_hasTransform, metalRough_offset, metalRough_scale, metalRough_rotation);

    if (hasMetalRoughTex == 1)
    {
        vec3 mr = texture(metalRoughTex, uvMR).rgb;
        metallic *= mr.b;
        roughness *= mr.g;
    }

    float NdotL = max(dot(N, L), 0.0);

    vec3 diffuse = baseColor * NdotL;

    FragColor = vec4(diffuse, 1.0);
}