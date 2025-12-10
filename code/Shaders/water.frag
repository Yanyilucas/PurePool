#version 410 core

in vec3 WorldPos;
in vec3 Normal;
in vec4 clipSpacePosReal;

in vec2 TexCoords;
in vec3 vTangent;
in vec3 vBitangent;
in vec3 vNormal;

out vec4 FragColor;

// Textures
uniform sampler2D reflectionTex;
uniform sampler2D refractionTex;
uniform sampler2D refractionDepthTex;
// Distortion maps
uniform sampler2D dudvMap;
// Time and wave parameters
uniform float time;
uniform float dudvOffset;
uniform float waveStrength;
uniform float normalRippleStrength;  // 控制法线micro-ripples强度

// Water parameters
uniform float fresnelPower;
uniform float deepBoost;
uniform float eta;                // 水面折射率
uniform vec3 absorptionCoeff;     //Beer-Lambert 吸收系数
uniform float inScatteringColor;  //水体自身散射颜色

// Camera matrices and position
uniform mat4 view;
uniform mat4 projection;
uniform vec4 cameraPos;
uniform vec2 nearFarPlanes;

float LinearizeDepth(float depth, vec2 nearFar)
{
    float z = depth * 2.0 - 1.0;  // Back to NDC
    return (2.0 * nearFar.x * nearFar.y) / (nearFar.y + nearFar.x - z * (nearFar.y - nearFar.x));
}

void main()
{
    //* Simple geometric normal for liminal indoor pool
    // ------------------------------
    vec3 V = normalize(cameraPos.xyz - WorldPos);
    vec3 I = -V;

    //* 采样DUDV贴图获取扰动
    // ------------------------------
    // 真实相机 NDC
    vec2 ndcReal = clipSpacePosReal.xy / clipSpacePosReal.w;
    vec2 uvReal = ndcReal * 0.5 + 0.5;
    // Hybrid DUDV：两层屏幕空间扰动（室内水池）
    vec2 dudvSample1 = texture(dudvMap, uvReal + vec2(time * 0.05, time * 0.03)).rg;
    vec2 dudvSample2 = texture(dudvMap, uvReal * 1.35 - vec2(time * 0.02, -time * 0.04)).rg;
    vec2 dudv = (dudvSample1 + dudvSample2) * 0.5;
    dudv = dudv * 2.0 - 1.0;

    // Create subtle normal perturbation for micro-ripples
    // Use controlled scale to maintain liminal pool tranquility
    vec3 baseNormal = normalize(vNormal);
    vec3 tangentPerturbation = vec3(dudv.x, 0.0, dudv.y) * normalRippleStrength;
    vec3 N = normalize(baseNormal + tangentPerturbation);

    // Scale DUDV for UV distortion (separate control)
    dudv *= waveStrength;
    // 用物理折射方向调节折射扰动强度
    vec3 refractedDir = refract(I, N, 1.0 / eta);
    float bendFactor = clamp(length(refractedDir.xy / max(1e-3, refractedDir.z)), 0.0, 1.5);
    vec2 uvRealDistorted = clamp(uvReal + dudv * bendFactor, 0.001, 0.999);

    //* Fresnel计算(基于 η 的 Schlick 近似)
    // ------------------------------
    // Improved Fresnel: angle between normal and view vector

    float cosTheta = clamp(dot(N, V), 0.0, 1.0);
    // 物理基底反射率 F0 = ((eta - 1)/(eta + 1))^2
    float F0 = pow((eta - 1.0) / (eta + 1.0), 2.0);
    float fresnelFactor = F0 + (1.0 - F0) * pow(1.0 - cosTheta, fresnelPower);
    fresnelFactor = clamp(fresnelFactor, 0.0, 1.0);

    //* 从FBO采样反射和折射纹理
    // ------------------------------
    vec3 reflectionColor =
        texture(reflectionTex, vec2(uvRealDistorted.x, 1.0 - uvRealDistorted.y)).rgb;
    vec3 refractionColor = texture(refractionTex, uvRealDistorted).rgb;

    //* 水深计算与颜色混合
    // ------------------------------
    float depthValue = texture(refractionDepthTex, uvRealDistorted).r;
    float sceneDepthVS =
        LinearizeDepth(depthValue, nearFarPlanes);  //水下场景深度（视空间线性深度）
    vec4 viewPosWater = view * vec4(WorldPos, 1.0);
    float waterDepthVS = -viewPosWater.z;  //水面深度（视空间线性深度,相机看向 -Z 方向）

    float thickness = sceneDepthVS - waterDepthVS;  //水体厚度（视空间线性深度）
    thickness = max(thickness, 0.0);

    // Beer-Lambert：按通道计算透射率 T(d) = exp(-σ * d)
    vec3 transmittance = exp(-absorptionCoeff * thickness * deepBoost);
    vec3 finalRefraction =
        refractionColor * transmittance + inScatteringColor * (1.0 - transmittance);

    //DEBUG: 仅显示反射颜色
    // FragColor = vec4(reflectionColor, 1.0);
    // return;
    //* Fresnel混合反射和折射颜色
    // ------------------------------
    vec3 finalColor = mix(finalRefraction, reflectionColor, fresnelFactor);

    FragColor = vec4(finalColor, 0.85);
}