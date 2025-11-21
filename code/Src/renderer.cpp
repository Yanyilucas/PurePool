#include "renderer.h"
#include"skybox.h"
#include "scene_object.h"

Renderer::Renderer(int width, int height) : SCR_WIDTH(width), SCR_HEIGHT(height) {

    model = std::make_shared<Model>("../resources/blender/Pools.gltf");
    model->Load();
    camera = std::make_unique<Camera>(model->GetModelCamOpts());

    /*more render modules can be added here*/
    renderModules.push_back(std::make_shared<Skybox>());
    renderModules.push_back(std::make_shared<SceneObject>(*model));
}

void Renderer::Init() {
    for (auto& module : renderModules) {
        module->Init();
    }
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