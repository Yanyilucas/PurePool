// SceneObject.h
#pragma once

#include <memory>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "irenderable.h"
#include "model.h"
#include "shader.h"

class SceneObject : public IRenderable {
public:
    SceneObject(const Model& model);

    // IRenderable 接口实现
    void Init() override;
    void Update(float dt) override;
    void Render(const glm::mat4& view,
        const glm::mat4& projection) override;

    // ===== 变换接口 =====
    void SetPosition(const glm::vec3& p);
    void SetRotationEuler(const glm::vec3& eulerDegrees);
    void SetScale(const glm::vec3& s);

    const glm::vec3& GetPosition() const { return position; }
    const glm::vec3& GetRotationEuler() const { return rotationEulerDeg; }
    const glm::vec3& GetScale() const { return scale; }

    /// 直接拿到当前的 model 矩阵（方便调试）
    glm::mat4 GetModelMatrix() const;


private:
    // ===== 渲染资源 =====
    std::vector<std::shared_ptr<Mesh>> meshes;
    std::vector<glm::mat4> meshLocalTransforms;
    std::shared_ptr<Shader> shader;  ///< 本对象使用的 Shader（可多个对象共享）

    // ===== 变换状态 =====
    glm::vec3 position{ 0.0f, 0.0f, 0.0f };
    glm::vec3 rotationEulerDeg{ 0.0f, 0.0f, 0.0f };  ///< XYZ 欧拉角（单位：度）
    glm::vec3 scale{ 1.0f, 1.0f, 1.0f };

    // ===== 内部工具函数 =====
    glm::mat4 ComputeModelMatrix() const;
};