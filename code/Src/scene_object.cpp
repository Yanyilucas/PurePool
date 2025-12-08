#include "scene_object.h"
#include "skybox.h"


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

void SceneObject::Render(const Camera& camera, float aspect)
{
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(aspect);
    glm::vec4 cameraPos = camera.GetPosition();

    shader->use();
    shader->setMat4("view", view);
    shader->setMat4("projection", projection);
    shader->setVec4("cameraPos", cameraPos);
    shader->setVec3("lightDir", glm::normalize(glm::vec3(-0.0f, -1.0f, -0.5f)));
    shader->setVec3("lightColor", glm::vec3(1.0f, 1.0f, 1.0f));
    glm::mat4 instanceM = ComputeModelMatrix();

    RenderNode(rootNodeIndex, instanceM);
}

void SceneObject::RenderWithClip(const Camera& camera, float aspect, const glm::vec4& clipPlane)
{
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(aspect);

    shader->use();
    shader->setMat4("view", view);
    shader->setMat4("projection", projection);
    shader->setVec4("clipPlane", clipPlane);
    shader->setVec3("lightDir", glm::normalize(glm::vec3(-0.3f, -1.0f, -0.2f)));
    shader->setVec3("lightColor", glm::vec3(1.0f));
    glm::mat4 instanceM = ComputeModelMatrix();

    RenderNode(rootNodeIndex, instanceM);
}

void SceneObject::RenderNode(int nodeIndex, const glm::mat4& parentTransform) {
    const ModelNode& node = model->GetModelNodes()[nodeIndex];
    glm::mat4 globalXform = parentTransform * node.localTransform;
    //渲染该节点的 Mesh（如果有的话）
    if (node.meshIndex >= 0) {
        const auto& mesh = model->GetMeshes()[node.meshIndex];
        const PBRMaterial& material = model->GetMaterials()[mesh->GetMaterialIndex()];
        shader->setMat4("model", globalXform);
        shader->SetMaterial(material, *model);
        // Bind IBL maps from Skybox singleton if available
        Skybox* sb = Skybox::Instance();
        if (sb) {
            glActiveTexture(GL_TEXTURE10);
            glBindTexture(GL_TEXTURE_CUBE_MAP, sb->GetIrradianceMap());
            shader->setInt("irradianceMap", 10);

            glActiveTexture(GL_TEXTURE11);
            glBindTexture(GL_TEXTURE_CUBE_MAP, sb->GetPrefilterMap());
            shader->setInt("prefilterMap", 11);

            glActiveTexture(GL_TEXTURE12);
            glBindTexture(GL_TEXTURE_2D, sb->GetBRDFLUT());
            shader->setInt("brdfLUT", 12);

            shader->setInt("prefilterMaxMipLevels", 5);
        }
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
