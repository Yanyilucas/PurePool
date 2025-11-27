#include "renderer.h"
#include"skybox.h"
#include "scene_object.h"

Renderer::Renderer(int width, int height) : SCR_WIDTH(width), SCR_HEIGHT(height) {
    model = std::make_shared<Model>("../resources/blender/pools_final.glb");
    model->GetModelCamInfos();
    camera = std::make_unique<Camera>(model->GetModelCamInfos());

    /*more render modules can be added here*/
    renderModules.push_back(std::make_shared<Skybox>());

    for (int nodeIndex = 0; nodeIndex < model->GetModelNodes().size(); ++nodeIndex) {
        const ModelNode& node = model->GetModelNodes()[nodeIndex];
        if (node.meshIndex >= 0) { // 仅渲染包含 Mesh 的节点
            renderModules.push_back(
                std::make_shared<SceneObject>(model.get(), nodeIndex)
            );
        }
    }
}

void Renderer::Init() {
    for (auto& module : renderModules) {
        module->Init();
    }
    glEnable(GL_FRAMEBUFFER_SRGB);
}

void Renderer::Update(float dt) {
    for (auto& module : renderModules) {
        module->Update(dt);
    }
}

void Renderer::Render() {
    glm::mat4 view = camera->GetViewMatrix();
    glm::mat4 projection = camera->GetProjectionMatrix(static_cast<float>(SCR_WIDTH) / SCR_HEIGHT);
    for (auto& module : renderModules) {
        module->Render(view, projection);
    }
}

Camera& Renderer::GetCamera() const {
    return *camera;
}