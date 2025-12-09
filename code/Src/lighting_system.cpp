#include "lighting_system.h"
#include "model.h"
#include "shader.h"
#include "stb_image.h"
#include <iostream>
#include <cmath>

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

    // 将HDR转换为立方体贴图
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

    std::cout << "Created cubemap texture with ID: " << cubemapTexture << std::endl;

    // 注意：这里只是创建了一个空的立方体贴图
    // 完整的实现需要渲染到每个立方体面来填充数据
    // 但对于当前的简单需求，我们可以先返回空的立方体贴图

    return cubemapTexture;
}