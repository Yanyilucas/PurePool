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

    //* baseColor(含纹理)
    // ------------------------------
    vec3 baseColor = baseColorFactor.rgb;

    // 对 baseColor 的 UV 应用 KHR_texture_transform
    vec2 uvBase = ApplyTexTransform(
        vUV, baseColor_hasTransform, baseColor_offset, baseColor_scale, baseColor_rotation);

    if (hasBaseColorTex == 1)
    {
        baseColor *= texture(baseColorTex, uvBase).rgb;
    }

    //* metallic & roughness
    // ------------------------------
    //TODO 这里只参与存储,没有真实BRDF计算
    float metallic = metallicFactor;
    float roughness = roughnessFactor;

    vec2 uvMR = ApplyTexTransform(
        vUV, metalRough_hasTransform, metalRough_offset, metalRough_scale, metalRough_rotation);

    if (hasMetalRoughTex == 1)
    {
        vec3 mr = texture(metalRoughTex, uvMR).rgb;
        metallic *= mr.b;
        roughness *= mr.g;
    }

    // Lambert 漫反射
    float NdotL = max(dot(N, L), 0.0);
    vec3 diffuse = baseColor * NdotL;

    // TODO：未来你可以在这里接一个真正的 Cook-Torrance BRDF，把 metallic/roughness 用起来
    FragColor = vec4(diffuse, 1.0);
}