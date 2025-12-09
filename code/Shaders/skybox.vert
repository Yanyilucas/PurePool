#version 410 core
layout(location = 0) in vec3 aPos;

uniform mat4 view;
uniform mat4 projection;
uniform vec4 clipPlane;

out vec3 TexCoords;

void main()
{
    // 使用原始的纹理坐标，不进行翻转
    TexCoords = aPos;
    vec4 pos = projection * view * vec4(aPos, 1.0);
    gl_ClipDistance[0] = dot(vec4(aPos, 1.0), clipPlane);
    gl_Position = pos.xyww;
}
