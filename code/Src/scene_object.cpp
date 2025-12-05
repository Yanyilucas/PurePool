#include "scene_object.h"
#include <iostream>


SceneObject::SceneObject(const Model* model, int rootNodeIndex)
    : model(model), rootNodeIndex(rootNodeIndex)
{
    position = glm::vec3(0.0f);
    rotationEulerDeg = glm::vec3(0.0f);
    scale = glm::vec3(1.0f);
}

void SceneObject::Init() {
    shader = std::make_unique<Shader>(
        "../code/Shaders/mesh_pbr.vert",
        "../code/Shaders/mesh_pbr.frag"
    );
}

void SceneObject::Update(float /*dt*/) {
    // 默认不做动画
}

void SceneObject::Render(const glm::mat4& view, const glm::mat4& projection)
{
    shader->use();
    shader->setMat4("view", view);
    shader->setMat4("projection", projection);
    shader->setVec3("lightDir", glm::normalize(glm::vec3(-0.3f, -1.0f, -0.2f)));
    shader->setVec3("lightColor", glm::vec3(1.0f));

    // 从视图矩阵中正确提取相机位置并传递给着色器
    // 视图矩阵的逆矩阵的第四列包含相机的世界坐标
    glm::mat4 viewInverse = glm::inverse(view);
    glm::vec3 cameraPosition = glm::vec3(viewInverse[3][0], viewInverse[3][1], viewInverse[3][2]);
    shader->setVec3("u_CameraPosition", cameraPosition);

    // 添加切线向量处理
    // 这里不需要额外的处理，因为切线向量已经在顶点着色器中通过模型变换矩阵正确传递

    glm::mat4 instanceM = ComputeModelMatrix();

    RenderNode(rootNodeIndex, instanceM);
}

void SceneObject::RenderNode(int nodeIndex, const glm::mat4& parentTransform) {
    const ModelNode& node = model->GetModelNodes()[nodeIndex];
    auto& nodes = model->GetModelNodes();
    glm::mat4 globalXform = parentTransform * node.localTransform;
    //渲染该节点的 Mesh（如果有的话）
    if (node.meshIndex >= 0) {
        const auto& mesh = model->GetMeshes()[node.meshIndex];
        const PBRMaterial& material = model->GetMaterials()[mesh->GetMaterialIndex()];

        // 添加调试输出
        // std::cout << "Rendering mesh at node " << nodeIndex << " with material index " << mesh->GetMaterialIndex() << std::endl;

        shader->setMat4("model", globalXform);
        shader->SetMaterial(material, *model);
        mesh->Draw();
    }

    // 不需要递归渲染子节点
    // for (int childIndex : node.children) {
    //     RenderNode(childIndex, globalXform);
    // }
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