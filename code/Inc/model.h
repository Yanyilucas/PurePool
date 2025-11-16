#pragma once
#include "irenderable.h"
#include "shader.h"
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <glad/glad.h>

namespace tinygltf {
    class Model;
    struct Primitive;
}

class Model : public IRenderable {
public:
    explicit Model(const std::string& path);

    void Init() override;
    void Update(float dt) override;
    void Render(const glm::mat4& view, const glm::mat4& projection) override;

private:
    struct Mesh {
        GLuint vao, vbo, ebo;
        int indexCount;
    };

    std::string filePath;
    std::vector<Mesh> meshes;

    void LoadGLTF();     // tinygltf 加载器
    Mesh ProcessMesh(const tinygltf::Model& model, const tinygltf::Primitive& primitive);
    std::unique_ptr<Shader> shader;
};