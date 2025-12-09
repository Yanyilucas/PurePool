#include "lighting_system.h"
#include "model.h"
#include "shader.h"
#include "stb_image.h"
#include <iostream>
#include <cmath>
#include <vector>
#include <algorithm>
#include <glm/glm.hpp>

LightingSystem::LightingSystem() {
}

LightingSystem::~LightingSystem() {
    // 清理OpenGL资源
    if (environmentLighting_.environmentMap != 0) {
        glDeleteTextures(1, &environmentLighting_.environmentMap);
    }
    if (environmentLighting_.irradianceMap != 0) {
        glDeleteTextures(1, &environmentLighting_.irradianceMap);
    }
    if (environmentLighting_.prefilterMap != 0) {
        glDeleteTextures(1, &environmentLighting_.prefilterMap);
    }
    if (environmentLighting_.brdfLUT != 0) {
        glDeleteTextures(1, &environmentLighting_.brdfLUT);
    }
    if (cubeVAO_ != 0) {
        glDeleteVertexArrays(1, &cubeVAO_);
    }
    if (quadVAO_ != 0) {
        glDeleteVertexArrays(1, &quadVAO_);
    }
}

void LightingSystem::Init() {
    // 设置默认环境光
    environmentLighting_.ambientColor = glm::vec3(0.02f, 0.02f, 0.02f);
    environmentLighting_.ambientIntensity = 0.5f;  // 降低环境光强度

    // 添加默认主光源（太阳光）
    Light mainLight;
    mainLight.type = LightType::DIRECTIONAL;
    mainLight.direction = glm::normalize(glm::vec3(-0.2f, -1.0f, -0.3f));
    mainLight.color = glm::vec3(1.0f, 0.9f, 0.8f);
    mainLight.intensity = 0.8f;  // 降低默认强度

    lights_.push_back(mainLight);
}

void LightingSystem::LoadHDREnvironment(const std::string& hdrPath) {
    std::cout << "Loading HDR environment: " << hdrPath << std::endl;

    // 加载HDR纹理
    GLuint hdrTexture = LoadHDRTexture(hdrPath);
    if (hdrTexture == 0) {
        std::cerr << "Failed to load HDR texture: " << hdrPath << std::endl;
        return;
    }

    // 重新启用HDR转换功能
    GLuint cubemapTexture = ConvertHDRToCubemap(hdrTexture);
    if (cubemapTexture != 0) {
        environmentLighting_.hasHDREnvironment = true;
        environmentLighting_.environmentMap = cubemapTexture;
        std::cout << "HDR environment converted to cubemap successfully" << std::endl;
    }
    else {
        std::cerr << "Failed to convert HDR to cubemap" << std::endl;
    }

    // 清理临时HDR纹理
    glDeleteTextures(1, &hdrTexture);
}GLuint LightingSystem::LoadHDRTexture(const std::string& path) {
    stbi_set_flip_vertically_on_load(true);
    int width, height, nrComponents;
    float* data = stbi_loadf(path.c_str(), &width, &height, &nrComponents, 0);

    if (!data) {
        std::cerr << "Failed to load HDR image: " << path << std::endl;
        return 0;
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, width, height, 0, GL_RGB, GL_FLOAT, data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
    return textureID;
}

void LightingSystem::AddLight(const Light& light) {
    lights_.push_back(light);
}

void LightingSystem::RemoveLight(int index) {
    if (index >= 0 && index < lights_.size()) {
        lights_.erase(lights_.begin() + index);
    }
}

void LightingSystem::ClearLights() {
    lights_.clear();
}

void LightingSystem::LoadLightsFromModel(const Model* model) {
    if (!model || !model->HasLights()) {
        std::cout << "No lights found in glTF model" << std::endl;
        return;
    }

    const float intensityScale = 0.001f;  // 强度控制系数，大幅降低glTF光源强度
    const auto& modelLights = model->GetLights();
    for (auto light : modelLights) {
        light.intensity *= intensityScale;  // 应用强度控制
        AddLight(light);
        std::cout << "Added light with scaled intensity: " << light.intensity << std::endl;
    }

    std::cout << "Loaded " << modelLights.size() << " lights from glTF model with intensity scale " << intensityScale << std::endl;
}glm::vec3 LightingSystem::GetMainLightDirection() const {
    // 返回第一个平行光的方向，如果没有则返回默认值
    for (const auto& light : lights_) {
        if (light.type == LightType::DIRECTIONAL) {
            return light.direction;
        }
    }
    return glm::vec3(-0.2f, -1.0f, -0.3f); // 默认方向
}

glm::vec3 LightingSystem::GetMainLightColor() const {
    // 返回第一个平行光的颜色，如果没有则返回默认值
    for (const auto& light : lights_) {
        if (light.type == LightType::DIRECTIONAL) {
            return light.color * light.intensity;
        }
    }
    return glm::vec3(1.0f, 0.9f, 0.8f); // 默认颜色
}

void LightingSystem::BindLightingToShader(Shader& shader, const glm::vec3& cameraPos) const {
    shader.use();

    // 设置环境光
    shader.setVec3("ambientLight", environmentLighting_.ambientColor * environmentLighting_.ambientIntensity);

    // 设置相机位置
    shader.setVec3("cameraPos", cameraPos);

    // 设置光源数量
    int numLights = std::min(static_cast<int>(lights_.size()), 32); // 限制最大光源数量
    shader.setInt("numLights", numLights);

    // 设置各个光源
    for (int i = 0; i < numLights; ++i) {
        const Light& light = lights_[i];
        std::string lightBase = "lights[" + std::to_string(i) + "]";

        shader.setInt(lightBase + ".type", static_cast<int>(light.type));
        shader.setVec3(lightBase + ".position", light.position);
        shader.setVec3(lightBase + ".direction", light.direction);
        shader.setVec3(lightBase + ".color", light.color);
        shader.setFloat(lightBase + ".intensity", light.intensity * lightIntensityMultiplier_);
        shader.setFloat(lightBase + ".constant", light.constant);
        shader.setFloat(lightBase + ".linear", light.linear);
        shader.setFloat(lightBase + ".quadratic", light.quadratic);
        shader.setFloat(lightBase + ".innerConeAngle", light.innerConeAngle);
        shader.setFloat(lightBase + ".outerConeAngle", light.outerConeAngle);
    }

    // 为了兼容现有代码，也设置旧的uniform
    if (!lights_.empty() && lights_[0].type == LightType::DIRECTIONAL) {
        shader.setVec3("lightDir", lights_[0].direction);
        shader.setVec3("lightColor", lights_[0].color * lights_[0].intensity * lightIntensityMultiplier_);
    }
}

void LightingSystem::Update(float deltaTime) {
    // 这里可以添加动态光源的更新逻辑
    // 例如：移动光源、闪烁效果等
}

GLuint LightingSystem::CreateCubemap(int width, int height, GLenum internalFormat) {
    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    for (unsigned int i = 0; i < 6; ++i) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, internalFormat,
            width, height, 0, GL_RGB, GL_FLOAT, nullptr);
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    return textureID;
}

void LightingSystem::GenerateIrradianceMap(GLuint environmentMap) {
    // TODO: 实现辐照度图生成
    // 这需要专门的着色器来计算漫反射积分
}

void LightingSystem::GeneratePrefilterMap(GLuint environmentMap) {
    // TODO: 实现预滤波图生成
    // 这需要专门的着色器来预计算镜面反射
}

void LightingSystem::GenerateBRDFLUT() {
    // TODO: 实现BRDF查找纹理生成
}

void LightingSystem::RenderCube() {
    // TODO: 实现立方体渲染（用于环境贴图处理）
}

void LightingSystem::RenderQuad() {
    // TODO: 实现四边形渲染（用于后处理）
}

GLuint LightingSystem::ConvertHDRToCubemap(GLuint hdrTexture) {
    // 这是一个简化的实现，创建一个基于HDR纹理采样的立方体贴图
    // 在更完整的实现中，这需要使用专门的着色器来正确投影HDR到立方体面

    const int CUBEMAP_SIZE = 512; // 立方体贴图大小

    // 创建立方体贴图
    GLuint cubemapTexture;
    glGenTextures(1, &cubemapTexture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);

    // 为每个立方体面分配存储空间
    for (unsigned int i = 0; i < 6; ++i) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB16F,
            CUBEMAP_SIZE, CUBEMAP_SIZE, 0, GL_RGB, GL_FLOAT, nullptr);
    }

    // 设置纹理参数
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // 简化的HDR到立方体贴图转换
    // 获取HDR纹理尺寸
    glBindTexture(GL_TEXTURE_2D, hdrTexture);
    int hdrWidth, hdrHeight;
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &hdrWidth);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &hdrHeight);

    // 简单的CPU端处理：读取HDR纹理数据
    std::vector<float> hdrData(hdrWidth * hdrHeight * 3);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_FLOAT, hdrData.data());

    // 为每个立方体面生成正确的球面投影数据
    std::vector<float> faceData(CUBEMAP_SIZE * CUBEMAP_SIZE * 3);

    // 修正的立方体面方向向量，确保与OpenGL标准一致
    glm::vec3 faceDirections[6][3] = {
        // +X face (right) - GL_TEXTURE_CUBE_MAP_POSITIVE_X
        {glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, -1.0f, 0.0f)},
        // -X face (left) - GL_TEXTURE_CUBE_MAP_NEGATIVE_X  
        {glm::vec3(-1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f, -1.0f, 0.0f)},
        // +Y face (top) - GL_TEXTURE_CUBE_MAP_POSITIVE_Y
        {glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)},
        // -Y face (bottom) - GL_TEXTURE_CUBE_MAP_NEGATIVE_Y
        {glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f)},
        // +Z face (front) - GL_TEXTURE_CUBE_MAP_POSITIVE_Z
        {glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f)},
        // -Z face (back) - GL_TEXTURE_CUBE_MAP_NEGATIVE_Z
        {glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(-1.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f)}
    };

    for (int face = 0; face < 6; ++face) {
        glm::vec3 normal = faceDirections[face][0];
        glm::vec3 tangent = faceDirections[face][1];
        glm::vec3 bitangent = faceDirections[face][2];

        for (int y = 0; y < CUBEMAP_SIZE; ++y) {
            for (int x = 0; x < CUBEMAP_SIZE; ++x) {
                // 计算立方体面上的纹理坐标 [-1, 1]
                // 使用与JPG立方体贴图相同的Y轴处理方式
                float u = (2.0f * x / (CUBEMAP_SIZE - 1)) - 1.0f;
                float v = (2.0f * y / (CUBEMAP_SIZE - 1)) - 1.0f; // 不翻转，保持与JPG一致

                // 计算3D方向向量
                glm::vec3 direction = glm::normalize(normal + u * tangent + v * bitangent);

                // 将方向向量转换为球面坐标
                float phi = atan2(direction.z, direction.x);     // 方位角 [-π, π]
                float theta = acos(std::max(-1.0f, std::min(1.0f, direction.y))); // 极角 [0, π]

                // 转换为HDR纹理坐标 [0, 1]
                float hdrU = (phi + M_PI) / (2.0f * M_PI);       // [0, 1]
                float hdrV = theta / M_PI;                        // [0, 1]

                // 在HDR纹理中采样，应用Y轴翻转以匹配JPG立方体贴图
                int hdrX = (int)(hdrU * (hdrWidth - 1));
                int hdrY = (int)((1.0f - hdrV) * (hdrHeight - 1)); // Y轴翻转

                // 确保坐标在有效范围内
                hdrX = std::max(0, std::min(hdrWidth - 1, hdrX));
                hdrY = std::max(0, std::min(hdrHeight - 1, hdrY));

                int hdrIndex = (hdrY * hdrWidth + hdrX) * 3;
                int faceIndex = (y * CUBEMAP_SIZE + x) * 3;

                // 复制RGB数据并应用色调映射
                for (int c = 0; c < 3; ++c) {
                    float color = hdrData[hdrIndex + c];
                    // 改进的色调映射，保持更多细节
                    faceData[faceIndex + c] = color / (1.0f + color * 0.5f);
                }
            }
        }

        // 上传到立方体贴图的对应面
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGB16F,
            CUBEMAP_SIZE, CUBEMAP_SIZE, 0, GL_RGB, GL_FLOAT, faceData.data());
    }

    std::cout << "HDR to cubemap conversion completed, texture ID: " << cubemapTexture << std::endl;

    return cubemapTexture;
}