// SceneObject.cpp
#include "scene_object.h"


SceneObject::SceneObject(const Model& model, const std::string& meshPrefix /*= ""*/) : meshPrefix(meshPrefix)
{
    meshes = model.GetMeshesByPrefix(meshPrefix);
    meshLocalTransforms = model.GetTransformsByPrefix(meshPrefix);
    // 默认变换：原点、零旋转、单位缩放
    position = glm::vec3(0.0f);
    rotationEulerDeg = glm::vec3(0.0f);
    scale = glm::vec3(1.0f);
}

void SceneObject::Init() {
    shader = std::make_unique<Shader>(
        "../code/Shaders/mesh_example.vert",
        "../code/Shaders/mesh_example.frag"
    );
}

void SceneObject::Update(float /*dt*/) {
    // 默认不做动画
}

void SceneObject::Render(const glm::mat4& view,
    const glm::mat4& projection) {
    shader->use();
    shader->setMat4("view", view);
    shader->setMat4("projection", projection);
    shader->setVec3("lightDir", glm::normalize(glm::vec3(-0.3f, -1.0f, -0.2f)));
    shader->setVec3("lightColor", glm::vec3(1.0f));
    shader->setVec3("albedo", glm::vec3(1.0f, 1.0f, 1.0f));

    glm::mat4 modelRoot = ComputeModelMatrix();

    for (size_t i = 0; i < meshes.size(); i++) {
        glm::mat4 M = modelRoot * meshLocalTransforms[i];
        shader->setMat4("model", M);
        meshes[i]->Draw();
    }
}

// ===== 变换相关 =====

void SceneObject::SetPosition(const glm::vec3& p) {
    position = p;
}

void SceneObject::SetRotationEuler(const glm::vec3& eulerDegrees) {
    rotationEulerDeg = eulerDegrees;
}

void SceneObject::SetScale(const glm::vec3& s) {
    scale = s;
}

glm::mat4 SceneObject::GetModelMatrix() const {
    return ComputeModelMatrix();
}

glm::mat4 SceneObject::ComputeModelMatrix() const {
    glm::mat4 model(1.0f);

    // 1. 平移
    model = glm::translate(model, position);

    // 2. 旋转（注意顺序：Z * Y * X）
    glm::vec3 rad = glm::radians(rotationEulerDeg);
    model = glm::rotate(model, rad.x, glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, rad.y, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, rad.z, glm::vec3(0.0f, 0.0f, 1.0f));

    // 3. 缩放
    model = glm::scale(model, scale);

    return model;
}