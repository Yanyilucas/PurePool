#include "lighting_system.h"
#include "model.h"
#include "shader.h"
#include "stb_image.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <vector>
#include <algorithm>
#include <glm/glm.hpp>

// 常量定义
const int CUBEMAP_SIZE = 512;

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

        // 生成IBL预计算贴图
        GenerateIrradianceMap(cubemapTexture);
        GeneratePrefilterMap(cubemapTexture);
        GenerateBRDFLUT();

        std::cout << "IBL precomputation completed" << std::endl;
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

    // IBL纹理绑定
    if (environmentLighting_.hasHDREnvironment &&
        environmentLighting_.irradianceMap != 0 &&
        environmentLighting_.prefilterMap != 0 &&
        environmentLighting_.brdfLUT != 0) {

        shader.setInt("hasIBL", 1);

        // 绑定IBL纹理到纹理单元
        glActiveTexture(GL_TEXTURE10);
        glBindTexture(GL_TEXTURE_CUBE_MAP, environmentLighting_.irradianceMap);
        shader.setInt("irradianceMap", 10);

        glActiveTexture(GL_TEXTURE11);
        glBindTexture(GL_TEXTURE_CUBE_MAP, environmentLighting_.prefilterMap);
        shader.setInt("prefilterMap", 11);

        glActiveTexture(GL_TEXTURE12);
        glBindTexture(GL_TEXTURE_2D, environmentLighting_.brdfLUT);
        shader.setInt("brdfLUT", 12);

        // 重置纹理单元到默认值
        glActiveTexture(GL_TEXTURE0);
    }
    else {
        shader.setInt("hasIBL", 0);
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
    std::cout << "Generating irradiance map..." << std::endl;

    // 创建辐照度图立方体贴图
    environmentLighting_.irradianceMap = CreateCubemap(32, 32, GL_RGB16F);

    // 创建和编译辐照度卷积着色器
    Shader irradianceShader("../code/Shaders/cubemap.vert", "../code/Shaders/irradiance_convolution.frag");

    // 设置投影矩阵（90度FOV用于立方体贴图）
    glm::mat4 captureProjection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);
    glm::mat4 captureViews[] = {
        glm::lookAt(glm::vec3(0.0f), glm::vec3(1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(-1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f,  1.0f,  0.0f), glm::vec3(0.0f,  0.0f,  1.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f, -1.0f,  0.0f), glm::vec3(0.0f,  0.0f, -1.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f,  0.0f,  1.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f,  0.0f, -1.0f), glm::vec3(0.0f, -1.0f,  0.0f))
    };

    // 创建帧缓冲用于渲染
    GLuint captureFBO, captureRBO;
    glGenFramebuffers(1, &captureFBO);
    glGenRenderbuffers(1, &captureRBO);

    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 32, 32);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, captureRBO);

    // 设置着色器
    irradianceShader.use();
    irradianceShader.setInt("environmentMap", 0);
    irradianceShader.setMat4("projection", captureProjection);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, environmentMap);

    glViewport(0, 0, 32, 32); // 不要忘记配置视口到立方体贴图的尺寸
    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    for (unsigned int i = 0; i < 6; ++i)
    {
        irradianceShader.setMat4("view", captureViews[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, environmentLighting_.irradianceMap, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        RenderCube();
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // 重置视口 (需要获取当前窗口尺寸)
    GLFWwindow* win = glfwGetCurrentContext();
    if (win) {
        int width, height;
        glfwGetFramebufferSize(win, &width, &height);
        glViewport(0, 0, width, height);
    }

    // 清理
    glDeleteFramebuffers(1, &captureFBO);
    glDeleteRenderbuffers(1, &captureRBO);

    std::cout << "Irradiance map generated successfully" << std::endl;
}

void LightingSystem::GeneratePrefilterMap(GLuint environmentMap) {
    std::cout << "Generating prefilter map..." << std::endl;

    // 创建预滤波立方体贴图
    environmentLighting_.prefilterMap = CreateCubemap(128, 128, GL_RGB16F);
    glBindTexture(GL_TEXTURE_CUBE_MAP, environmentLighting_.prefilterMap);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);

    // 创建和编译预滤波着色器
    Shader prefilterShader("../code/Shaders/cubemap.vert", "../code/Shaders/prefilter.frag");

    // 设置投影矩阵
    glm::mat4 captureProjection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);
    glm::mat4 captureViews[] = {
        glm::lookAt(glm::vec3(0.0f), glm::vec3(1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(-1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f,  1.0f,  0.0f), glm::vec3(0.0f,  0.0f,  1.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f, -1.0f,  0.0f), glm::vec3(0.0f,  0.0f, -1.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f,  0.0f,  1.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f,  0.0f, -1.0f), glm::vec3(0.0f, -1.0f,  0.0f))
    };

    // 创建帧缓冲
    GLuint captureFBO, captureRBO;
    glGenFramebuffers(1, &captureFBO);
    glGenRenderbuffers(1, &captureRBO);

    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 128, 128);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, captureRBO);

    prefilterShader.use();
    prefilterShader.setInt("environmentMap", 0);
    prefilterShader.setMat4("projection", captureProjection);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, environmentMap);

    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    unsigned int maxMipLevels = 5;
    for (unsigned int mip = 0; mip < maxMipLevels; ++mip)
    {
        // 根据mip级别调整帧缓冲尺寸
        unsigned int mipWidth = static_cast<unsigned int>(128 * std::pow(0.5, mip));
        unsigned int mipHeight = static_cast<unsigned int>(128 * std::pow(0.5, mip));
        glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, mipWidth, mipHeight);
        glViewport(0, 0, mipWidth, mipHeight);

        float roughness = (float)mip / (float)(maxMipLevels - 1);
        prefilterShader.setFloat("roughness", roughness);
        for (unsigned int i = 0; i < 6; ++i)
        {
            prefilterShader.setMat4("view", captureViews[i]);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, environmentLighting_.prefilterMap, mip);

            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            RenderCube();
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // 重置视口
    GLFWwindow* win = glfwGetCurrentContext();
    if (win) {
        int width, height;
        glfwGetFramebufferSize(win, &width, &height);
        glViewport(0, 0, width, height);
    }

    // 清理
    glDeleteFramebuffers(1, &captureFBO);
    glDeleteRenderbuffers(1, &captureRBO);

    std::cout << "Prefilter map generated successfully" << std::endl;
}

void LightingSystem::GenerateBRDFLUT() {
    std::cout << "Generating BRDF LUT..." << std::endl;

    // 创建2D纹理用于BRDF LUT
    glGenTextures(1, &environmentLighting_.brdfLUT);
    glBindTexture(GL_TEXTURE_2D, environmentLighting_.brdfLUT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, 512, 512, 0, GL_RG, GL_FLOAT, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // 创建帧缓冲
    GLuint captureFBO, captureRBO;
    glGenFramebuffers(1, &captureFBO);
    glGenRenderbuffers(1, &captureRBO);

    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glBindRenderbuffer(GL_RENDERBUFFER, captureRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 512, 512);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, environmentLighting_.brdfLUT, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, captureRBO);

    glViewport(0, 0, 512, 512);
    Shader brdfShader("../code/Shaders/brdf.vert", "../code/Shaders/brdf.frag");
    brdfShader.use();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    RenderQuad();

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // 重置视口
    GLFWwindow* win = glfwGetCurrentContext();
    if (win) {
        int width, height;
        glfwGetFramebufferSize(win, &width, &height);
        glViewport(0, 0, width, height);
    }

    // 清理
    glDeleteFramebuffers(1, &captureFBO);
    glDeleteRenderbuffers(1, &captureRBO);

    std::cout << "BRDF LUT generated successfully" << std::endl;
}

void LightingSystem::RenderCube() {
    // 初始化立方体VAO（如果尚未创建）
    if (cubeVAO_ == 0) {
        float vertices[] = {
            // back face
            -1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f, // bottom-left
             1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 1.0f, 1.0f, // top-right
             1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 1.0f, 0.0f, // bottom-right         
             1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 1.0f, 1.0f, // top-right
            -1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f, // bottom-left
            -1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 1.0f, // top-left
            // front face
            -1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f, // bottom-left
             1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 0.0f, // bottom-right
             1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 1.0f, // top-right
             1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 1.0f, // top-right
            -1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 1.0f, // top-left
            -1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f, // bottom-left
            // left face
            -1.0f,  1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 1.0f, 0.0f, // top-right
            -1.0f,  1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 1.0f, 1.0f, // top-left
            -1.0f, -1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 1.0f, // bottom-left
            -1.0f, -1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 1.0f, // bottom-left
            -1.0f, -1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f, // bottom-right
            -1.0f,  1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 1.0f, 0.0f, // top-right
            // right face
             1.0f,  1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 1.0f, 0.0f, // top-left
             1.0f, -1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 1.0f, // bottom-right
             1.0f,  1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 1.0f, 1.0f, // top-right         
             1.0f, -1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 1.0f, // bottom-right
             1.0f,  1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 1.0f, 0.0f, // top-left
             1.0f, -1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f, // bottom-left     
             // bottom face
             -1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 1.0f, // top-right
              1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 1.0f, 1.0f, // top-left
              1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 1.0f, 0.0f, // bottom-left
              1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 1.0f, 0.0f, // bottom-left
             -1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f, // bottom-right
             -1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 1.0f, // top-right
             // top face
             -1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 1.0f, // top-left
              1.0f,  1.0f , 1.0f,  0.0f,  1.0f,  0.0f, 1.0f, 0.0f, // bottom-right
              1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 1.0f, 1.0f, // top-right     
              1.0f,  1.0f,  1.0f,  0.0f,  1.0f,  0.0f, 1.0f, 0.0f, // bottom-right
             -1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 1.0f, // top-left
             -1.0f,  1.0f,  1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f  // bottom-left        
        };

        GLuint cubeVBO;
        glGenVertexArrays(1, &cubeVAO_);
        glGenBuffers(1, &cubeVBO);

        glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glBindVertexArray(cubeVAO_);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    }

    // 渲染立方体
    glBindVertexArray(cubeVAO_);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
}

void LightingSystem::RenderQuad() {
    // 初始化四边形VAO（如果尚未创建）
    if (quadVAO_ == 0) {
        float quadVertices[] = {
            // positions        // texture Coords
            -1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
            -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
             1.0f,  1.0f, 0.0f, 1.0f, 1.0f,
             1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
        };

        GLuint quadVBO;
        glGenVertexArrays(1, &quadVAO_);
        glGenBuffers(1, &quadVBO);

        glBindVertexArray(quadVAO_);
        glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    }

    // 渲染四边形
    glBindVertexArray(quadVAO_);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);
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