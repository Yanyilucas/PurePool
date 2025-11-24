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

class Model {
public:
    explicit Model(const std::string& path);
    bool Load(); //Load gltf file
    const std::vector<std::shared_ptr<Mesh>>& GetMeshes() const;
    const std::vector<glm::mat4>& GetMeshLocalTransforms() const;
    const std::vector<std::string>& GetMeshNames() const;
    const CamOpts& GetModelCamOpts() const;
    std::vector<std::shared_ptr<Mesh>> GetMeshesByPrefix(const std::string& prefix) const;
    std::vector<glm::mat4> GetTransformsByPrefix(const std::string& prefix) const;
private:
    std::string filePath;

    //gltf model data
    std::vector<std::shared_ptr<Mesh>> meshes;
    std::vector<glm::mat4> meshLocalTransforms;
    std::vector<std::string> meshNames;
    std::vector<CamOpts> cameras;

    // process scene graph nodes recursively
    void ProcessNode(
        const tinygltf::Model& gltf,
        const tinygltf::Node& node,
        const glm::mat4& parentTransform
    );

    // process a single mesh primitive and return a Mesh object
    std::shared_ptr<Mesh> ProcessMesh(
        const tinygltf::Model& gltf,
        const tinygltf::Primitive& prim
    );

};