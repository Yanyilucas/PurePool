#include "model.h"
#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <tiny_gltf.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <iostream>

Model::Model(const std::string& path) :filePath(path) {
    Load();
    // std::cout << "Model loaded: " << path << std::endl;
    // for (const auto& name : meshNames) {
    //     std::cout << " Mesh: " << name << std::endl;
    // }
}

const std::vector<std::shared_ptr<Mesh>>& Model::GetMeshes() const {
    return meshes;
}
const std::vector<glm::mat4>& Model::GetMeshLocalTransforms() const {
    return meshLocalTransforms;
}
const std::vector<std::string>& Model::GetMeshNames() const {
    return meshNames;
}

const CamOpts& Model::GetModelCamOpts() const {
    return cameras[0];
}

std::vector<std::shared_ptr<Mesh>> Model::GetMeshesByPrefix(const std::string& prefix) const {
    std::vector<std::shared_ptr<Mesh>> result;
    for (size_t i = 0; i < meshNames.size(); i++) {
        const std::string& name = meshNames[i];
        if (name.rfind(prefix, 0) == 0) {
            result.push_back(meshes[i]);
        }
    }
    return result;
}

std::vector<glm::mat4> Model::GetTransformsByPrefix(const std::string& prefix) const {
    std::vector<glm::mat4> result;
    for (size_t i = 0; i < meshNames.size(); i++) {
        const std::string& name = meshNames[i];
        if (name.rfind(prefix, 0) == 0) {
            result.push_back(meshLocalTransforms[i]);
        }
    }
    return result;
}

bool Model::Load() {
    tinygltf::TinyGLTF loader;
    tinygltf::Model gltfModel;
    std::string err;
    std::string warn;
    bool ret = false;
    if (filePath.size() >= 4 &&
        filePath.substr(filePath.size() - 4) == ".glb") {
        // Binary glTF
        std::cout << "Loading glb file: " << filePath << std::endl;
        ret = loader.LoadBinaryFromFile(&gltfModel, &err, &warn, filePath);
    }
    else {
        // ASCII glTF
        std::cout << "Loading glTF file: " << filePath << std::endl;
        ret = loader.LoadASCIIFromFile(&gltfModel, &err, &warn, filePath);
    }
    if (!warn.empty()) { std::cerr << "Warning: " << warn << std::endl; }
    if (!err.empty()) { std::cerr << "Error: " << err << std::endl; }
    if (!ret) {
        std::cerr << "Failed to load glTF: " << filePath << std::endl;
        return false;
    }

    meshes.clear();
    meshLocalTransforms.clear();
    meshNames.clear();

    const tinygltf::Scene& scene = gltfModel.scenes[gltfModel.defaultScene];
    for (int nodeIndex : scene.nodes) {
        const tinygltf::Node& node = gltfModel.nodes[nodeIndex];
        ProcessNode(gltfModel, node, glm::mat4(1.0f));
    }
    return true;
}

static glm::mat4 ComposeTRS(const tinygltf::Node& node) {
    glm::vec3 translation(0.0f);
    if (node.translation.size() == 3) {
        translation = glm::vec3(
            static_cast<float>(node.translation[0]),
            static_cast<float>(node.translation[1]),
            static_cast<float>(node.translation[2]));
    }

    glm::quat rotation(1.0f, 0.0f, 0.0f, 0.0f);
    if (node.rotation.size() == 4) {
        rotation = glm::quat(
            static_cast<float>(node.rotation[3]),
            static_cast<float>(node.rotation[0]),
            static_cast<float>(node.rotation[1]),
            static_cast<float>(node.rotation[2]));
    }

    glm::vec3 scale(1.0f);
    if (node.scale.size() == 3) {
        scale = glm::vec3(
            static_cast<float>(node.scale[0]),
            static_cast<float>(node.scale[1]),
            static_cast<float>(node.scale[2]));
    }

    glm::mat4 T = glm::translate(glm::mat4(1.0f), translation);
    glm::mat4 R = glm::mat4_cast(rotation);
    glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);

    return T * R * S;
}

void Model::ProcessNode(const tinygltf::Model& gltf, const tinygltf::Node& node, const glm::mat4& parentTransform) {
    glm::mat4 localTransform = ComposeTRS(node);
    glm::mat4 globalTransform = parentTransform * localTransform;


    if (node.mesh >= 0 && node.mesh < static_cast<int>(gltf.meshes.size())) {
        const tinygltf::Mesh& mesh = gltf.meshes[node.mesh];
        for (const auto& primitive : mesh.primitives) {
            std::shared_ptr<Mesh> meshPtr = ProcessMesh(gltf, primitive);
            if (!meshPtr) continue;

            meshes.push_back(meshPtr);
            meshLocalTransforms.push_back(globalTransform);
            meshNames.push_back(mesh.name);
        }
    }

    if (node.camera >= 0 && node.camera < static_cast<int>(gltf.cameras.size())) {
        const tinygltf::Camera& srcCam = gltf.cameras[node.camera];
        CamOpts camInfo;
        // ========== 1. 从 globalTransform 提取相机姿态 ==========
        glm::vec3 position = glm::vec3(globalTransform[3]);
        glm::vec3 right = glm::vec3(globalTransform[0]);
        glm::vec3 up = glm::vec3(globalTransform[1]);
        glm::vec3 forward = -glm::vec3(globalTransform[2]); // glTF camera looks along -Z

        camInfo.POSITION = position;
        camInfo.WORLD_UP = glm::normalize(up);

        // 根据 forward 向量反算 yaw/pitch
        forward = glm::normalize(forward);

        float yaw = glm::degrees(std::atan2(forward.z, forward.x));
        float pitch = glm::degrees(std::asin(forward.y));

        camInfo.YAW = yaw;
        camInfo.PITCH = pitch;

        // ========== 3. FOV / znear / zfar（glTF 参数） ==========
        if (srcCam.type == "perspective") {
            camInfo.FOV = glm::degrees(float(srcCam.perspective.yfov));
            camInfo.NEAR_PLANE = static_cast<float>(srcCam.perspective.znear);
            camInfo.FAR_PLANE = static_cast<float>(srcCam.perspective.zfar);
        }
        cameras.push_back(camInfo);
    }
    // 递归处理子节点
    for (int childIndex : node.children) {
        const tinygltf::Node& childNode = gltf.nodes[childIndex];
        ProcessNode(gltf, childNode, globalTransform);
    }
}

std::shared_ptr<Mesh> Model::ProcessMesh(const tinygltf::Model& gltf, const tinygltf::Primitive& prim)
{
    // ------------------------------
    // 1. Validate index accessor
    // ------------------------------
    if (prim.indices < 0) {
        std::cerr << "[Model] Primitive has no indices.\n";
        return nullptr;
    }

    const tinygltf::Accessor& indexAccessor = gltf.accessors[prim.indices];
    const tinygltf::BufferView& indexView = gltf.bufferViews[indexAccessor.bufferView];
    const tinygltf::Buffer& indexBuffer = gltf.buffers[indexView.buffer];

    const unsigned char* indexData = indexBuffer.data.data()
        + indexView.byteOffset
        + indexAccessor.byteOffset;

    std::vector<unsigned int> indices;
    indices.reserve(indexAccessor.count);

    // ------------------------------
    // 2. Parse index buffer
    // ------------------------------
    if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) {
        const uint16_t* buf = reinterpret_cast<const uint16_t*>(indexData);
        for (size_t i = 0; i < indexAccessor.count; i++)
            indices.push_back(static_cast<unsigned int>(buf[i]));
    }
    else if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT) {
        const uint32_t* buf = reinterpret_cast<const uint32_t*>(indexData);
        for (size_t i = 0; i < indexAccessor.count; i++)
            indices.push_back(buf[i]);
    }
    else {
        std::cerr << "[Model] Unsupported index component type.\n";
        return nullptr;
    }

    // ------------------------------
    // 3. Determine vertex count
    // POSITION attribute is mandatory
    // ------------------------------
    if (prim.attributes.find("POSITION") == prim.attributes.end()) {
        std::cerr << "[Model] Primitive missing POSITION attribute.\n";
        return nullptr;
    }

    const int posAccessorIndex = prim.attributes.at("POSITION");
    const tinygltf::Accessor& posAccessor = gltf.accessors[posAccessorIndex];
    size_t vertexCount = posAccessor.count;

    std::vector<Vertex> vertices(vertexCount);

    // ------------------------------
    // Helper lambda: Read attribute
    // ------------------------------
    auto ReadAttribute = [&](const char* attrName,
        std::function<void(size_t, const unsigned char*)> assignFn)
        {
            if (prim.attributes.find(attrName) == prim.attributes.end())
                return;

            const int accessorIndex = prim.attributes.at(attrName);
            const tinygltf::Accessor& accessor = gltf.accessors[accessorIndex];
            const tinygltf::BufferView& view = gltf.bufferViews[accessor.bufferView];
            const tinygltf::Buffer& buffer = gltf.buffers[view.buffer];

            const unsigned char* dataPtr = buffer.data.data()
                + view.byteOffset
                + accessor.byteOffset;

            size_t stride = accessor.ByteStride(view);
            if (stride == 0) {
                std::cerr << "[Model] Invalid stride in attribute.\n";
                return;
            }

            for (size_t i = 0; i < accessor.count; i++)
                assignFn(i, dataPtr + stride * i);
        };

    // ------------------------------
    // 4. Read POSITION
    // ------------------------------
    ReadAttribute("POSITION", [&](size_t i, const unsigned char* ptr) {
        const float* f = reinterpret_cast<const float*>(ptr);
        vertices[i].Position = glm::vec3(f[0], f[1], f[2]);
        });

    // ------------------------------
    // 5. Read NORMAL (optional)
    // ------------------------------
    ReadAttribute("NORMAL", [&](size_t i, const unsigned char* ptr) {
        const float* f = reinterpret_cast<const float*>(ptr);
        vertices[i].Normal = glm::vec3(f[0], f[1], f[2]);
        });

    // ------------------------------
    // 6. Read TEXCOORD_0 (optional)
    // ------------------------------
    ReadAttribute("TEXCOORD_0", [&](size_t i, const unsigned char* ptr) {
        const float* f = reinterpret_cast<const float*>(ptr);
        vertices[i].TexCoords = glm::vec2(f[0], f[1]);
        });

    // ------------------------------
    // 7. Read TANGENT (optional, glTF uses vec4)
    // ------------------------------
    ReadAttribute("TANGENT", [&](size_t i, const unsigned char* ptr) {
        const float* f = reinterpret_cast<const float*>(ptr);
        vertices[i].Tangent = glm::vec3(f[0], f[1], f[2]);
        // f[3] is handedness (ignored for now)
        });

    // ------------------------------
    // Construct final Mesh object
    // ------------------------------
    return std::make_shared<Mesh>(vertices, indices);
}
