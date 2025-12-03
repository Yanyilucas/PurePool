#include "water_surface.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

WaterSurface::WaterSurface(const Model* model, int nodeIndex)
    : SceneObject(model, nodeIndex) {
}

void WaterSurface::Init() {
    shader = std::make_unique<Shader>(
        "../code/Shaders/water.vert",
        "../code/Shaders/water.frag"
    );


    if (!dudvMap_.LoadFromFile("../resources/water/water_dudv.png", false))
        std::cerr << "[WaterSurface] failed to load dudv map." << std::endl;
    if (!normalMap_.LoadFromFile("../resources/water/water_normal.png", false))
        std::cerr << "[WaterSurface] failed to load normal map." << std::endl;
}

void WaterSurface::Update(float dt) {
    // 时间推进 (用于波纹/扰动等)
    time_ += dt;

    // dudv offset 用于滚动水面
    dudvOffset_ += waveSpeed_ * dt;
    if (dudvOffset_ > 1.0f) dudvOffset_ -= 1.0f; // 保持在 [0,1] 之间
}

void WaterSurface::Render(const Camera& camera, float aspect)
{

    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(aspect);
    glm::vec4 cameraPos = camera.GetPosition();

    if (!shader) return;
    shader->use();
    // --- Set common matrices ---
    shader->setMat4("view", view);
    shader->setMat4("projection", projection);
    shader->setVec4("cameraPos", cameraPos);
    // SceneObject 提供 ComputeModelMatrix()
    glm::mat4 instanceM = ComputeModelMatrix(); // 目前是单位，可以以后给水面加平移/旋转
    glm::mat4 modelMatrix = instanceM * model->GetModelNodes()[rootNodeIndex].localTransform;
    shader->setMat4("model", modelMatrix);
    // --- 动态扰动参数 ---
    shader->setFloat("time", time_);
    shader->setFloat("dudvOffset", dudvOffset_);
    shader->setFloat("waveStrength", waveStrength_);
    shader->setFloat("fresnelBias", fresnelBias_);
    shader->setFloat("fresnelScale", fresnelScale_);
    shader->setFloat("fresnelPower", fresnelPower_);
    shader->setVec3("shallowColor", shallowColor_);
    shader->setVec3("deepColor", deepColor_);

    // --- Bind Water-specific textures ---
    // 0: reflection
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, reflectionTex_);
    shader->setInt("reflectionTex", 0);

    // 1: refraction
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, refractionTex_);
    shader->setInt("refractionTex", 1);

    // 2: refraction depth texture
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, refractionDepthTex_);
    shader->setInt("refractionDepthTex", 2);

    // 3: dudv
    dudvMap_.Bind(3);
    shader->setInt("dudvMap", 3);

    // 4: normal map
    normalMap_.Bind(4);
    shader->setInt("normalMap", 4);

    // --- Render mesh ---
    // SceneObject 带有 mesh 渲染逻辑，直接复用：
    const ModelNode& node = model->GetModelNodes()[rootNodeIndex];

    if (node.meshIndex >= 0) {
        const auto& mesh = model->GetMeshes()[node.meshIndex];
        mesh->Draw();   // 不要材质
    }
}