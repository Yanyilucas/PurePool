#include "renderer.h"
#include"skybox.h"
#include "water_surface.h"
#include "utils.h"

Renderer::Renderer(int width, int height)
    :SCR_WIDTH(width), SCR_HEIGHT(height),
    reflectionFBO_(width, height),
    refractionFBO_(width, height) {
    model = std::make_shared<Model>("../resources/blender/pools.glb");
    model->GetModelCamInfos();
    camera = std::make_unique<Camera>(model->GetModelCamInfos());

    /*more render modules can be added here*/
    renderModules.push_back(std::make_shared<Skybox>());

    for (int nodeIndex = 0; nodeIndex < model->GetModelNodes().size(); ++nodeIndex) {
        const ModelNode& node = model->GetModelNodes()[nodeIndex];
        if (node.meshIndex >= 0) { // 仅渲染包含 Mesh 的节点
            if (matchPrefixIgnoreCase(node.name, "water"))
                transparentModules.push_back(std::make_shared<WaterSurface>(model.get(), nodeIndex));
            else
                renderModules.push_back(std::make_shared<SceneObject>(model.get(), nodeIndex));
        }
    }
}

void Renderer::Init() {
    reflectionFBO_.Init(SCR_WIDTH, SCR_HEIGHT);
    refractionFBO_.Init(SCR_WIDTH, SCR_HEIGHT);

    for (auto& module : renderModules) {
        module->Init();
    }
    for (auto& module : transparentModules) {
        module->Init();

        WaterSurface* water = dynamic_cast<WaterSurface*>(module.get());
        if (water) {
            water->SetReflectionTexture(reflectionFBO_.GetColorTexture());
            water->SetRefractionTexture(refractionFBO_.GetColorTexture());
            water->SetRefractionDepthTexture(refractionFBO_.GetDepthTexture());
        }
    }
    glEnable(GL_FRAMEBUFFER_SRGB);
    glEnable(GL_BLEND); // enable transparency
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void Renderer::Update(float dt) {
    for (auto& module : renderModules) {
        module->Update(dt);
    }
    for (auto& module : transparentModules) {
        module->Update(dt);
    }
}

void Renderer::Render() {
    glEnable(GL_CLIP_DISTANCE0);
    glm::mat4 view = camera->GetViewMatrix();
    glm::mat4 projection = camera->GetProjectionMatrix(static_cast<float>(SCR_WIDTH) / SCR_HEIGHT);
    // TODO sigle-pass pipeline -> multi-pass pipeline
    for (auto& module : renderModules) {
        module->Render(view, projection);
    }
    for (auto& module : transparentModules) {
        module->Render(view, projection);
    }
}

Camera& Renderer::GetCamera() const {
    return *camera;
}