#version 410 core
in vec3 vNormal;
in vec3 vWorldPos;
in vec2 vUV;
in vec2 vUV2;
// 添加从顶点着色器传入的切线和副切线
in vec3 vTangent;
in vec3 vBitangent;

out vec4 FragColor;

uniform vec3 lightDir;
uniform vec3 cameraPos;   // 相机位置
uniform vec3 lightColor;  // 光源颜色/强度

uniform vec4 baseColorFactor;
uniform float metallicFactor;
uniform float roughnessFactor;

// IBL maps
uniform samplerCube irradianceMap;
uniform samplerCube prefilterMap;
uniform sampler2D brdfLUT;
uniform int prefilterMaxMipLevels;

uniform sampler2D baseColorTex;
uniform sampler2D metalRoughTex;
uniform sampler2D normalTex;

uniform int hasBaseColorTex;
uniform int hasMetalRoughTex;
uniform int hasNormalTex;

// Texture coordinate set indices
uniform int baseColor_texCoordSet;
uniform int metalRough_texCoordSet;
uniform int normal_texCoordSet;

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

// KHR_texture_transform for normal
uniform int normal_hasTransform;
uniform vec2 normal_offset;
uniform vec2 normal_scale;
uniform float normal_rotation;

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

// 根据纹理坐标集索引选择正确的纹理坐标
vec2 GetTexCoord(int texCoordSet)
{
    if (texCoordSet == 0)
    {
        return vUV;
    }
    else
    {
        return vUV2;
    }
}

// D - Trowbridge-Reitz GGX 法线分布函数
float DistributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float nom = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = 3.1415926 * denom * denom;  // Pi * denom^2

    return nom / denom;
}

// G - Schlick-GGX 几何遮蔽函数 (Smith's method)
float GeometrySchlickGGX(float NdotV, float roughness)
{
    // K 因子 for direct lighting
    float k = (roughness * roughness) / 2.0;

    float nom = NdotV;
    float denom = NdotV * (1.0 - k) + k;

    return nom / denom;
}
float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);

    return ggx1 * ggx2;
}
// F - Schlick 菲涅尔近似
vec3 FresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

void main()
{
    // 构建TBN矩阵用于法线贴图
    vec3 T = normalize(vTangent);
    vec3 B = normalize(vBitangent);
    vec3 N = normalize(vNormal);
    mat3 TBN = mat3(T, B, N);

    // 从法线贴图获取法线
    vec3 normalFromMap = vec3(0.0, 0.0, 1.0);  // 默认法线
    if (hasNormalTex == 1)
    {
        vec2 uvNormal = ApplyTexTransform(GetTexCoord(normal_texCoordSet),
                                          normal_hasTransform,
                                          normal_offset,
                                          normal_scale,
                                          normal_rotation);
        normalFromMap = texture(normalTex, uvNormal).rgb;
        normalFromMap = normalize(normalFromMap * 2.0 - 1.0);  // 转换到[-1,1]范围
    }

    // 使用TBN矩阵将法线从切线空间转换到世界空间
    vec3 worldNormal = normalize(TBN * normalFromMap);

    vec3 L = normalize(-lightDir);
    vec3 V = normalize(cameraPos - vWorldPos);
    vec3 H = normalize(L + V);

    vec3 baseColor = baseColorFactor.rgb;
    // baseColor 纹理采样，应用 KHR_texture_transform
    vec2 uvBase = ApplyTexTransform(GetTexCoord(baseColor_texCoordSet),
                                    baseColor_hasTransform,
                                    baseColor_offset,
                                    baseColor_scale,
                                    baseColor_rotation);

    if (hasBaseColorTex == 1)
    {
        baseColor *= texture(baseColorTex, uvBase).rgb;
    }

    float metallic = metallicFactor;
    float roughness = roughnessFactor;

    // metallic-roughness 纹理采样，同样应用 transform
    vec2 uvMR = ApplyTexTransform(GetTexCoord(metalRough_texCoordSet),
                                  metalRough_hasTransform,
                                  metalRough_offset,
                                  metalRough_scale,
                                  metalRough_rotation);

    if (hasMetalRoughTex == 1)
    {
        vec3 mr = texture(metalRoughTex, uvMR).rgb;
        metallic *= mr.b;
        roughness *= mr.g;
    }

    // PBR
    vec3 F0 = mix(vec3(0.04), baseColor, metallic);
    //PBR光照
    float NdotL = max(dot(worldNormal, L), 0.0);
    float NdotV = max(dot(worldNormal, V), 0.0);
    //高光BRDF
    vec3 F = FresnelSchlick(max(dot(H, V), 0.0), F0);
    float D = DistributionGGX(worldNormal, H, roughness);
    float G = GeometrySmith(worldNormal, V, L, roughness);
    vec3 specular = (D * G * F) / (4.0 * NdotL * NdotV + 0.0001);
    // 漫反射
    vec3 KS = F;
    vec3 KD = (vec3(1.0) - KS) * (1.0 - metallic);  //剩余的能量为漫反射
    vec3 diffuse = KD * baseColor / 3.1415926;

    // ------ direct lighting (unchanged) ------
    vec3 Lo_direct = (diffuse + specular) * lightColor * NdotL;

    // ------ Image Based Lighting (IBL) ------
    // diffuse IBL (irradiance)
    vec3 irradiance = texture(irradianceMap, worldNormal).rgb;
    vec3 diffuseIBL = irradiance * baseColor;

    // specular IBL
    vec3 R = reflect(-V, worldNormal);
    float NdotV_local = max(dot(worldNormal, V), 0.0);
    float lod = roughness * float(max(prefilterMaxMipLevels - 1, 1));
    vec3 prefilteredColor = textureLod(prefilterMap, R, lod).rgb;
    vec2 brdf = texture(brdfLUT, vec2(NdotV_local, roughness)).rg;
    vec3 specularIBL = prefilteredColor * (F * brdf.x + brdf.y);

    vec3 ambientIBL = diffuseIBL * (1.0 - metallic) + specularIBL;

    vec3 Lo = Lo_direct + ambientIBL;

    // 如果计算结果有问题，至少显示基础颜色
    if (any(isnan(Lo)) || any(isinf(Lo)))
    {
        FragColor = vec4(baseColor, 1.0);
    }
    else
    {
        FragColor = vec4(Lo, 1.0);
    }
}