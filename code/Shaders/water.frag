#version 410 core

in vec3 WorldPos;
in vec3 Normal;
in vec4 clipSpacePosReal;

in vec2 TexCoords;
in vec3 vTangent;
in vec3 vBitangent;
in vec3 vNormal;

out vec4 FragColor;

uniform sampler2D reflectionTex;
uniform sampler2D refractionTex;
uniform sampler2D refractionDepthTex;

uniform sampler2D dudvMap;
uniform sampler2D normalMap;

uniform float time;
uniform float dudvOffset;
uniform float waveStrength;

uniform float fresnelBias;
uniform float fresnelScale;
uniform float fresnelPower;

uniform vec3 shallowColor;
uniform vec3 deepColor;

uniform mat4 view;
uniform mat4 projection;
uniform vec4 cameraPos;

void main()
{
    // Build TBN
    vec3 T = normalize(vTangent);
    vec3 B = normalize(vBitangent);
    vec3 Ngeo = normalize(vNormal);
    mat3 TBN = mat3(T, B, Ngeo);

    // Sample normal map (micro-surface detail, model-space UV)
    vec3 nSample = texture(normalMap, TexCoords * 8.0).xyz;  // 8× tiling for fine waves
    nSample = nSample * 2.0 - 1.0;

    // Final shading normal
    vec3 N = normalize(TBN * nSample);

    //* 采样DUDV贴图获取扰动
    // ------------------------------
    // 真实相机 NDC
    vec2 ndcReal = clipSpacePosReal.xy / clipSpacePosReal.w;
    vec2 uvReal = ndcReal * 0.5 + 0.5;
    // Hybrid DUDV：两层屏幕空间扰动（室内水池）
    vec2 dudvSample1 = texture(
        dudvMap,
        uvReal + vec2(time * 0.05, time * 0.03)
    ).rg;

    vec2 dudvSample2 = texture(
        dudvMap,
        uvReal * 1.35 - vec2(time * 0.02, -time * 0.04)
    ).rg;

    vec2 dudv = (dudvSample1 + dudvSample2) * 0.5;
    dudv = dudv * 2.0 - 1.0;
    dudv *= waveStrength;

    vec2 uvRealDistorted = clamp(uvReal + dudv, 0.001, 0.999);

    //* Fresnel计算
    // ------------------------------
    // Improved Fresnel: angle between normal and view vector
    vec3 V = normalize(cameraPos.xyz - WorldPos);
    float cosTheta = clamp(dot(N, V), 0.0, 1.0);
    float fresnelFactor =
        fresnelBias + fresnelScale * pow(1.0 - cosTheta, fresnelPower);
    fresnelFactor = clamp(fresnelFactor, 0.0, 1.0);

    //* 从FBO采样反射和折射纹理
    // ------------------------------
    vec3 reflectionColor =
        texture(reflectionTex, vec2(uvRealDistorted.x, 1.0 - uvRealDistorted.y)).rgb;
    vec3 refractionColor = texture(refractionTex, uvRealDistorted).rgb;

    //* 水深计算与颜色混合
    // ------------------------------
    float depthValue = texture(refractionDepthTex, uvRealDistorted).r;
    //TODO 这里 waterDepth 简单写成 (1 - depthValue)，实际可以用线性化深度 + 水面位置重构真实距离
    float waterDepth = 1.0 - depthValue;
    vec3 depthColor = mix(shallowColor, deepColor, waterDepth);
    // 最终折射颜色混合水深颜色,权重 0.4 为手动调节
    vec3 finalRefraction = mix(refractionColor, depthColor, 0.4);

    //* Fresnel混合反射和折射颜色
    // ------------------------------
    vec3 finalColor = mix(finalRefraction, reflectionColor, fresnelFactor);

    FragColor = vec4(finalColor, 0.85);
}