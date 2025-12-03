#version 410 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec4 cameraPos;

uniform vec4 clipPlane;

out vec3 vNormal;
out vec3 vWorldPos;
out vec2 vUV;

void main()
{
    // 模型空间->世界空间
    vec4 worldPos = model * vec4(aPos, 1.0);
    vWorldPos = worldPos.xyz;
    vNormal = mat3(transpose(inverse(model))) * aNormal;
    vUV = aUV;

    gl_ClipDistance[0] = dot(worldPos, clipPlane);
    gl_Position = projection * view * worldPos;
}