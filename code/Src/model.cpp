#include <cstdint>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include "model.h"

// tinygltf 只有在一个 TU 里定义 IMPLEMENTATION
#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE_WRITE   // 不需要写图片，只读 glb/glTF
#define STB_IMAGE_IMPLEMENTATION      // tinygltf 内部用 stb_image 解码贴图
#include <tiny_gltf.h>

Model::Model(const std::string& path)
    : filePath(path) {
}

void Model::Init() {
    LoadGLTF();

    // 这里先复用你的 skybox shader，只是为了快速看到模型
    // 后面你可以换成专门的 model shader
    shader = std::make_unique<Shader>(
        "../code/Shaders/model.vert",
        "../code/Shaders/model.frag"
    );
}

void Model::Update(float /*dt*/) {
    // 当前不做动画
}

void Model::Render(const glm::mat4& view, const glm::mat4& projection) {
    if (!shader) return;

    shader->use();
    shader->setMat4("view", view);
    shader->setMat4("projection", projection);

    // === 预览模式：缩放模型到合理大小，并移出原点 ===
    glm::mat4 modelMat = glm::mat4(1.0f);
    modelMat = glm::scale(modelMat, glm::vec3(0.005f));
    shader->setMat4("model", modelMat);

    for (const auto& mesh : meshes) {
        glBindVertexArray(mesh.vao);
        glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
    }
    glBindVertexArray(0);
}

// glb / glTF 加载
void Model::LoadGLTF() {
    tinygltf::TinyGLTF loader;
    tinygltf::Model gltfModel;
    std::string err;
    std::string warn;

    bool ok = false;

    // 你现在用的是 .glb，这里直接使用二进制加载
    // 如果想兼容 .gltf，可以加扩展名判断
    ok = loader.LoadBinaryFromFile(&gltfModel, &err, &warn, filePath);

    if (!warn.empty()) {
        std::cerr << "[tinygltf warning] " << warn << std::endl;
    }

    if (!ok) {
        std::cerr << "Failed to load glTF/glb: " << err << std::endl;
        return;
    }

    if (gltfModel.scenes.empty()) {
        std::cerr << "No scene in glTF" << std::endl;
        return;
    }

    const tinygltf::Scene& scene = gltfModel.scenes[gltfModel.defaultScene];

    // 简单遍历根节点（够你现在测试用）
    for (int nodeIndex : scene.nodes) {
        const tinygltf::Node& node = gltfModel.nodes[nodeIndex];
        if (node.mesh >= 0) {
            const tinygltf::Mesh& mesh = gltfModel.meshes[node.mesh];
            for (const auto& prim : mesh.primitives) {
                meshes.push_back(ProcessMesh(gltfModel, prim));
            }
        }
    }

    std::cout << "Loaded glTF/glb: " << filePath
        << ", meshes = " << meshes.size() << std::endl;
}

Model::Mesh Model::ProcessMesh(const tinygltf::Model& model,
    const tinygltf::Primitive& primitive) {
    Mesh out{};

    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    // ========== POSITION ==========
    auto itPos = primitive.attributes.find("POSITION");
    if (itPos == primitive.attributes.end()) {
        std::cerr << "Mesh primitive missing POSITION attribute" << std::endl;
        return out;
    }
    const tinygltf::Accessor& posAccessor = model.accessors[itPos->second];
    const tinygltf::BufferView& posView = model.bufferViews[posAccessor.bufferView];
    const tinygltf::Buffer& posBuffer = model.buffers[posView.buffer];
    const float* posData = reinterpret_cast<const float*>(
        &posBuffer.data[posView.byteOffset + posAccessor.byteOffset]);

    // ========== NORMAL (optional) ==========
    const float* normalData = nullptr;
    bool hasNormal = false;
    auto itNormal = primitive.attributes.find("NORMAL");
    if (itNormal != primitive.attributes.end()) {
        hasNormal = true;
        const tinygltf::Accessor& nAccessor = model.accessors[itNormal->second];
        const tinygltf::BufferView& nView = model.bufferViews[nAccessor.bufferView];
        const tinygltf::Buffer& nBuffer = model.buffers[nView.buffer];
        normalData = reinterpret_cast<const float*>(
            &nBuffer.data[nView.byteOffset + nAccessor.byteOffset]);
    }

    // ========== 组装顶点数据：pos(3) + normal(3) ==========
    vertices.reserve(posAccessor.count * 6);
    for (size_t i = 0; i < posAccessor.count; ++i) {
        // position
        vertices.push_back(posData[i * 3 + 0]);
        vertices.push_back(posData[i * 3 + 1]);
        vertices.push_back(posData[i * 3 + 2]);

        // normal
        if (hasNormal) {
            vertices.push_back(normalData[i * 3 + 0]);
            vertices.push_back(normalData[i * 3 + 1]);
            vertices.push_back(normalData[i * 3 + 2]);
        }
        else {
            // 临时给一个 (0,1,0) 的法线，方便你先看到模型
            vertices.push_back(0.0f);
            vertices.push_back(1.0f);
            vertices.push_back(0.0f);
        }
    }

    // ========== 索引 ==========
    if (primitive.indices >= 0) {
        const tinygltf::Accessor& idxAccessor = model.accessors[primitive.indices];
        const tinygltf::BufferView& idxView = model.bufferViews[idxAccessor.bufferView];
        const tinygltf::Buffer& idxBuffer = model.buffers[idxView.buffer];
        const unsigned char* idxData =
            &idxBuffer.data[idxView.byteOffset + idxAccessor.byteOffset];

        indices.reserve(idxAccessor.count);

        for (size_t i = 0; i < idxAccessor.count; ++i) {
            unsigned int index = 0;
            switch (idxAccessor.componentType) {
            case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE: {
                index = *(reinterpret_cast<const uint8_t*>(idxData + i * sizeof(uint8_t)));
                break;
            }
            case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT: {
                index = *(reinterpret_cast<const uint16_t*>(idxData + i * sizeof(uint16_t)));
                break;
            }
            case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT: {
                index = *(reinterpret_cast<const uint32_t*>(idxData + i * sizeof(uint32_t)));
                break;
            }
            default:
                std::cerr << "Unsupported index component type: "
                    << idxAccessor.componentType << std::endl;
                break;
            }
            indices.push_back(index);
        }
    }
    else {
        // 没有索引的情况，这里可以按顺序生成 [0,1,2,...]
        indices.resize(posAccessor.count);
        for (size_t i = 0; i < posAccessor.count; ++i) {
            indices[i] = static_cast<unsigned int>(i);
        }
    }

    // ========== 上传到 OpenGL ==========
    glGenVertexArrays(1, &out.vao);
    glBindVertexArray(out.vao);

    glGenBuffers(1, &out.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, out.vbo);
    glBufferData(GL_ARRAY_BUFFER,
        vertices.size() * sizeof(float),
        vertices.data(),
        GL_STATIC_DRAW);

    glGenBuffers(1, &out.ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, out.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
        indices.size() * sizeof(unsigned int),
        indices.data(),
        GL_STATIC_DRAW);

    // layout: location 0 → position(3), location 1 → normal(3)
    const GLsizei stride = 6 * sizeof(float);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(float)));

    glBindVertexArray(0);

    out.indexCount = static_cast<int>(indices.size());
    return out;
}