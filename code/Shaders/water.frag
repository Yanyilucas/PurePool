

#version 410 core

in vec3 WorldPos;
in vec3 Normal;
in vec2 TexCoord;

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

void main()
{
    vec3 N = normalize(Normal);

    vec2 dudv = texture(dudvMap, vec2(TexCoord.x + dudvOffset, TexCoord.y)).rg;
    dudv = dudv * 2.0 - 1.0;
    dudv *= waveStrength;

    vec2 distortedCoords = TexCoord + vec2(dudv.x, dudv.y + dudvOffset);

    distortedCoords = clamp(distortedCoords, 0.001, 0.999);

    vec3 I = normalize(WorldPos - (inverse(view)[3]).xyz);
    float fresnelFactor =
        fresnelBias + fresnelScale * pow(1.0 - max(dot(N, -I), 0.0), fresnelPower);
    fresnelFactor = clamp(fresnelFactor, 0.0, 1.0);

    vec3 reflectionColor = texture(reflectionTex, distortedCoords).rgb;
    vec3 refractionColor = texture(refractionTex, distortedCoords).rgb;

    float depthValue = texture(refractionDepthTex, distortedCoords).r;

    float waterDepth = 1.0 - depthValue;
    vec3 depthColor = mix(shallowColor, deepColor, waterDepth);

    vec3 finalRefraction = mix(refractionColor, depthColor, 0.4);

    vec3 finalColor = mix(finalRefraction, reflectionColor, fresnelFactor);

    FragColor = vec4(finalColor, 0.85);
}