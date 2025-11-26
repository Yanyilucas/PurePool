#pragma once
#include <glm/glm.hpp>
#include "texture2d.h"

struct PBRTextureInfo {
    int textureIndex = -1;  // Model::textures[] index
    bool hasTexture() const { return textureIndex >= 0; }
};

struct PBRMaterial {
    std::string name;

    glm::vec4 baseColorFactor = glm::vec4(1.0f);
    PBRTextureInfo baseColorTexture;

    float metallicFactor = 1.0f;
    float roughnessFactor = 1.0f;
    PBRTextureInfo metallicRoughnessTexture;

    PBRTextureInfo normalTexture;
    PBRTextureInfo occlusionTexture;
    PBRTextureInfo emissiveTexture;

    glm::vec3 emissiveFactor = glm::vec3(0.0f);

    // 将来可扩展：KHR extension
};