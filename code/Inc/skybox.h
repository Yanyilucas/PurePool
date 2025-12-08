#pragma once
#include "stb_image.h"
#include "shader.h"
#include "irenderable.h"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <string>
#include <memory>

class Skybox : public IRenderable {
public:
    void Init() override;
    void Update(float dt) override;
    void Render(const Camera& camera, float aspect) override;
    void RenderWithClip(const Camera& camera, float aspect, const glm::vec4& clipPlane) override;
    // Global accessor (set during Init)
    static Skybox* Instance();
    // Public accessors for generated IBL maps
    unsigned int GetIrradianceMap() const;
    unsigned int GetPrefilterMap() const;
    unsigned int GetBRDFLUT() const;

private:
    unsigned int skyboxVAO = 0;
    unsigned int skyboxVBO = 0;
    unsigned int cubemapTexture = 0;
    // HDR/equirectangular source (float texture)
    unsigned int hdrTexture = 0;
    // generated environment cubemap from HDR
    unsigned int envCubemap = 0;
    // irradiance (diffuse) cubemap for IBL
    unsigned int irradianceMap = 0;
    // prefiltered (specular) environment map (mipmapped)
    unsigned int prefilterMap = 0;
    // BRDF 2D LUT texture
    unsigned int brdfLUT = 0;
    // helper to load HDR equirectangular maps
    unsigned int loadHDRTexture(const std::string& path);
    unsigned int loadCubemap(std::vector<std::string> faces);
    std::unique_ptr<Shader> shader;
    static Skybox* instance;
};

