

#version 410 core

in vec3 WorldPos;
in vec3 Normal;
in vec2 TexCoord;
in vec4 clipSpacePos;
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
    // 法线方向(世界空间)
    vec3 N = normalize(Normal);

    //* 采样DUDV贴图获取扰动
    // ------------------------------
    vec2 ndc = clipSpacePos.xy / clipSpacePos.w;  // -1~1
    vec2 screenUV = ndc * 0.5 + 0.5;
    vec2 dudv = texture(dudvMap, vec2(screenUV.x + dudvOffset, screenUV.y)).rg;
    dudv = dudv * 2.0 - 1.0;
    dudv *= waveStrength;

    // 扰动后的纹理坐标

    vec2 distortedCoords = screenUV + dudv;
    distortedCoords = clamp(distortedCoords, 0.001, 0.999);

    //* Fresnel计算
    // ------------------------------
    // 入射方向=从相机指向片元
    vec3 I = normalize(WorldPos - cameraPos.xyz);
    // Fresnel: 基于视角和法线夹角调整反射权重
    float fresnelFactor =
        fresnelBias + fresnelScale * pow(1.0 - max(dot(N, -I), 0.0), fresnelPower);
    fresnelFactor = clamp(fresnelFactor, 0.0, 1.0);

    //* 从FBO采样反射和折射纹理
    // ------------------------------
    vec3 reflectionColor = texture(reflectionTex, distortedCoords).rgb;
    vec3 refractionColor = texture(refractionTex, distortedCoords).rgb;

    //* 水深计算与颜色混合
    // ------------------------------
    float depthValue = texture(refractionDepthTex, distortedCoords).r;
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