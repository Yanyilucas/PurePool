#pragma once
#include <glm/glm.hpp>

class Camera;
class Shader;
class IRenderable {
public:
    virtual ~IRenderable() = default;
    virtual void Init() = 0;
    virtual void Update(float dt) = 0;
    virtual void Render(const Camera& camera, float aspect) = 0;
    // virtual void RenderWithClip(const Camera& camera, float aspect, const glm::vec4& clipPlane) = 0;
    // virtual void RenderShadow(const Shader& shadowShader) = 0;
};