#pragma once
#include <string>
#include <vector>
#include <memory>
#include "mesh.h"
#include "camera.h"

namespace tinygltf {
    class Model;
    struct Primitive;
    struct Node;
}

struct ModelNode {
    std::string name;
    glm::mat4 localTransform = glm::mat4(1.0f);
    glm::mat4 globalTransform = glm::mat4(1.0f);

    // model.meshes[meshIndex] gives a gltf mesh
    int meshIndex = -1;
    std::vector<int> children;
};

class Model {
public:
    explicit Model(const std::string& path);
    bool Load(); //Load gltf file
    const std::vector<std::shared_ptr<Mesh>>& GetMeshes() const { return meshes; };
    const std::vector<glm::mat4>& GetMeshLocalTransforms() const { return meshLocalTransforms; };
    const std::vector<std::string>& GetMeshNames() const { return meshNames; };
    const CamInfos& GetModelCamInfos() const { return cameras[0]; };
    const std::vector<ModelNode>& GetModelNodes() const { return modelNodes; };

    std::vector<std::shared_ptr<Mesh>> GetMeshesByPrefix(const std::string& prefix) const;
    std::vector<glm::mat4> GetTransformsByPrefix(const std::string& prefix) const;
    
private:
    std::string filePath;

    //gltf model data
    std::vector<std::shared_ptr<Mesh>> meshes;
    std::vector<glm::mat4> meshLocalTransforms;
    std::vector<std::string> meshNames;
    std::vector<CamInfos> cameras;
    std::vector<ModelNode> modelNodes;

    // process scene graph nodes recursively
    void ProcessNode(
        const tinygltf::Model& gltf,
        int nodeIndex,
        const glm::mat4& parentTransform
    );

    // process a single mesh primitive and return a Mesh object
    std::shared_ptr<Mesh> ProcessMesh(
        const tinygltf::Model& gltf,
        const tinygltf::Primitive& prim,
        int materialIndex
    );

};