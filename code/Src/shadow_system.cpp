#include "shadow_system.h"
#include "lighting_system.h"
#include "scene_object.h"
#include "shader.h"
#include <iostream>
#include <algorithm>

ShadowSystem::ShadowSystem(int shadowMapSize)
    : shadowMapSize_(shadowMapSize) {
}

ShadowSystem::~ShadowSystem() {
    Cleanup();
}

ShadowSystem::ShadowSystem(ShadowSystem&& other) noexcept
    : shadowFBO_(other.shadowFBO_)
    , shadowMap_(other.shadowMap_)
    , shadowMapSize_(other.shadowMapSize_)
    , lightSpaceMatrix_(other.lightSpaceMatrix_)
    , lightDirection_(other.lightDirection_)
    , hasValidLight_(other.hasValidLight_)
    , shadowBias_(other.shadowBias_)
    , shadowIntensity_(other.shadowIntensity_)
    , orthoSize_(other.orthoSize_)
    , nearPlane_(other.nearPlane_)
    , farPlane_(other.farPlane_) {

    // 清空源对象
    other.shadowFBO_ = 0;
    other.shadowMap_ = 0;
    other.hasValidLight_ = false;
}

ShadowSystem& ShadowSystem::operator=(ShadowSystem&& other) noexcept {
    if (this != &other) {
        Cleanup();

        shadowFBO_ = other.shadowFBO_;
        shadowMap_ = other.shadowMap_;
        shadowMapSize_ = other.shadowMapSize_;
        lightSpaceMatrix_ = other.lightSpaceMatrix_;
        lightDirection_ = other.lightDirection_;
        hasValidLight_ = other.hasValidLight_;
        shadowBias_ = other.shadowBias_;
        shadowIntensity_ = other.shadowIntensity_;
        orthoSize_ = other.orthoSize_;
        nearPlane_ = other.nearPlane_;
        farPlane_ = other.farPlane_;

        // 清空源对象
        other.shadowFBO_ = 0;
        other.shadowMap_ = 0;
        other.hasValidLight_ = false;
    }
    return *this;
}

void ShadowSystem::Init() {
    CreateShadowMap();
    shader_ = std::make_unique<Shader>("shaders/shadow.vert", "shaders/shadow.frag");
    std::cout << "ShadowSystem initialized with " << shadowMapSize_ << "x" << shadowMapSize_ << " shadow map" << std::endl;
}

void ShadowSystem::Update(const LightingSystem* lightingSystem, const glm::vec3& sceneCenter, float sceneRadius) {
    hasValidLight_ = false;

    if (!lightingSystem) {
        return;
    }

    // 查找主方向光
    const auto& lights = lightingSystem->GetLights();
    for (const auto& light : lights) {
        if (light.type == LightType::DIRECTIONAL) {
            lightDirection_ = glm::normalize(light.direction);
            hasValidLight_ = true;

            // 更新光空间矩阵
            UpdateLightSpaceMatrix(lightDirection_, sceneCenter, sceneRadius);
            break;
        }
    }

    if (!hasValidLight_) {
        std::cout << "Warning: No directional light found for shadow casting" << std::endl;
    }
}

void ShadowSystem::Render(const std::vector<std::shared_ptr<SceneObject>>& renderables) {
    if (!hasValidLight_) {
        return;
    }
    BeginShadowPass();
    shader_->use();
    shader_->setMat4("lightSpaceMatrix", lightSpaceMatrix_);
    for (const auto& obj : renderables) {
        //TODO: 阴影渲染
        obj->RenderShadow(*shader_);
    }
    EndShadowPass();
}

void ShadowSystem::BeginShadowPass() {
    if (!hasValidLight_ || shadowFBO_ == 0) {
        return;
    }

    // 绑定阴影帧缓冲
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO_);
    glViewport(0, 0, shadowMapSize_, shadowMapSize_);

    // 清除深度缓冲
    glClear(GL_DEPTH_BUFFER_BIT);

    // 启用深度测试，禁用颜色写入
    glEnable(GL_DEPTH_TEST);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);

    // 设置深度偏移以减少阴影失真
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 4.0f);
}

void ShadowSystem::EndShadowPass() {
    if (!hasValidLight_) {
        return;
    }

    // 恢复渲染状态
    glDisable(GL_POLYGON_OFFSET_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    // 解绑帧缓冲
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ShadowSystem::BindShadowToShader(Shader& shader) const {
    if (!hasValidLight_) {
        shader.setInt("hasShadow", 0);
        return;
    }

    shader.use();

    // 绑定阴影相关uniform
    shader.setInt("hasShadow", 1);
    shader.setMat4("lightSpaceMatrix", lightSpaceMatrix_);
    shader.setFloat("shadowBias", shadowBias_);
    shader.setFloat("shadowIntensity", shadowIntensity_);

    // 绑定阴影贴图到纹理单元13（避免与IBL冲突）
    glActiveTexture(GL_TEXTURE13);
    glBindTexture(GL_TEXTURE_2D, shadowMap_);
    shader.setInt("shadowMap", 13);

    // 重置到默认纹理单元
    glActiveTexture(GL_TEXTURE0);
}

void ShadowSystem::UpdateLightSpaceMatrix(const glm::vec3& lightDir, const glm::vec3& sceneCenter, float sceneRadius) {
    // 光源空间的变换

    // 从光源为只看向场景中心的位置
    glm::vec3 lightPos = sceneCenter - lightDir * (sceneRadius * 2.0f);
    glm::mat4 lightView = glm::lookAt(lightPos, sceneCenter, glm::vec3(0.0f, 1.0f, 0.0f));

    // 正交投影矩阵（适用于方向光）
    float orthoHalf = orthoSize_ * 0.5f;
    glm::mat4 lightProjection = glm::ortho(-orthoHalf, orthoHalf, -orthoHalf, orthoHalf, nearPlane_, farPlane_);

    // 计算光空间变换矩阵
    lightSpaceMatrix_ = lightProjection * lightView;
}

void ShadowSystem::CreateShadowMap() {
    // 我们需要生成一张深度贴图(Depth Map). 深度贴图是从光的透视图里渲染的深度纹理,用它计算阴影.
    // 因为我们需要将场景的渲染结果存储到一个纹理中,我们将再次需要帧缓冲

    // 清理旧资源
    Cleanup();

    // 为渲染的深度贴图创建一个帧缓冲对象
    glGenFramebuffers(1, &shadowFBO_);

    // 创建一个2D纹理,提供给帧缓冲的深度缓冲使用
    glGenTextures(1, &shadowMap_);
    glBindTexture(GL_TEXTURE_2D, shadowMap_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, shadowMapSize_, shadowMapSize_, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f }; // （超出阴影贴图范围的区域视为无阴影）
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    // 把生成的深度纹理作为帧缓冲的深度缓冲
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMap_, 0);
    // 不需要颜色缓冲
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    // 检查帧缓冲完整性
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Shadow framebuffer not complete!" << std::endl;
    }

    // 解绑帧缓冲
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void ShadowSystem::Cleanup() {
    if (shadowFBO_ != 0) {
        glDeleteFramebuffers(1, &shadowFBO_);
        shadowFBO_ = 0;
    }

    if (shadowMap_ != 0) {
        glDeleteTextures(1, &shadowMap_);
        shadowMap_ = 0;
    }
}