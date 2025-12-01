#pragma once
#include "scene_object.h"
#include "texture2d.h"
#include "shader.h"

class WaterSurface : public SceneObject {
public:
    WaterSurface(const Model* model, int nodeIndex);

    // 生命周期接口
    virtual void Init() override;
    virtual void Update(float dt) override;
    virtual void Render(const glm::mat4& view, const glm::mat4& projection) override;

    // Renderer 会通过这些接口塞进 FBO 纹理
    void SetReflectionTexture(unsigned int tex) { reflectionTex_ = tex; }
    void SetRefractionTexture(unsigned int tex) { refractionTex_ = tex; }
    void SetRefractionDepthTexture(unsigned int tex) { refractionDepthTex_ = tex; }

private:
    // shader
    std::unique_ptr<Shader> shader;

    // 波纹扰动资源
    Texture2D dudvMap_;
    Texture2D normalMap_;

    // 来自 renderer 的纹理（不是自己生成）
    GLuint reflectionTex_ = 0;
    GLuint refractionTex_ = 0;
    GLuint refractionDepthTex_ = 0;

    // 动态扰动参数
    float time_ = 0.0f;
    float dudvOffset_ = 0.0f;
    float waveSpeed_ = 0.05f;
    float waveStrength_ = 0.02f;

    // 水体光学参数（可选扩展）
    float fresnelBias_ = 0.1f;
    float fresnelScale_ = 1.0f;
    float fresnelPower_ = 3.0f;
    glm::vec3 shallowColor_ = glm::vec3(0.0f, 0.4f, 0.7f);
    glm::vec3 deepColor_ = glm::vec3(0.0f, 0.1f, 0.2f);
};