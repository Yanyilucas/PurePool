#include "renderer.h"
#include"skybox.h"


Renderer::Renderer(int width, int height) : SCR_WIDTH(width), SCR_HEIGHT(height) {
    camera = std::make_unique<Camera>();
    model = std::make_shared<Model>("../resources/blender/Pools.gltf");
    renderModules.push_back(std::make_shared<Skybox>());
    /*more render modules can be added here*/
    model->Load();
    std::cout << model->GetMeshes().size() << "\n";
    for (int i = 0; i < model->GetMeshes().size(); i++) {
        std::cout << "Mesh " << i
            << ", name = " << model->GetMeshNames()[i]
            << "\n";
    }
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