// SceneObject.cpp
#include "scene_object.h"

// 构造函数：只存指针，不做 GL 操作
SceneObject::SceneObject(const Model& model)
{
    meshes = model.GetMeshes();                    // vector of shared_ptr<Mesh>
    meshLocalTransforms = model.GetMeshLocalTransforms(); // vector of mat4
    // 默认变换：原点、零旋转、单位缩放
    position = glm::vec3(0.0f);
    rotationEulerDeg = glm::vec3(0.0f);
    scale = glm::vec3(1.0f);
}

void SceneObject::Init() {
    shader = std::make_unique<Shader>(
        "../code/Shaders/mesh.vert",
        "../code/Shaders/mesh.frag"
    );
}

void SceneObject::Update(float /*dt*/) {
    // 默认不做动画
    // 如果后面有需要（例如让水面缓慢起伏、物体旋转），可以在这里修改 position/rotation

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

    // 2. 旋转（注意顺序：Z * Y * X 或你自己约定的顺序）
    glm::vec3 rad = glm::radians(rotationEulerDeg);
    model = glm::rotate(model, rad.x, glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, rad.y, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, rad.z, glm::vec3(0.0f, 0.0f, 1.0f));

    // 3. 缩放
    model = glm::scale(model, scale);

    return model;
}