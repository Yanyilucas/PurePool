#include "renderer.h"
#include "utils.h"

Renderer::Renderer(int width, int height)
    :SCR_WIDTH(width), SCR_HEIGHT(height),
    reflectionFBO_(width, height),
    refractionFBO_(width, height) {
    model = std::make_shared<Model>("../resources/blender/pools_final.glb");
    model->GetModelCamInfos();
    camera = std::make_unique<Camera>(model->GetModelCamInfos());

    /*more render modules can be added here*/
    skybox = std::make_shared<Skybox>();

    for (int nodeIndex = 0; nodeIndex < model->GetModelNodes().size(); ++nodeIndex) {
        const ModelNode& node = model->GetModelNodes()[nodeIndex];
        if (node.meshIndex >= 0) { // 仅渲染包含 Mesh 的节点
            std::cout << "Found renderable node: " << node.name << std::endl;
            if (matchPrefixIgnoreCase(node.name, "water"))
                waterSurface = std::make_shared<WaterSurface>(model.get(), nodeIndex);
            else
                renderModules.push_back(std::make_shared<SceneObject>(model.get(), nodeIndex));
        }
    }
}

void Renderer::Init() {
    reflectionFBO_.Init(SCR_WIDTH, SCR_HEIGHT);
    refractionFBO_.Init(SCR_WIDTH, SCR_HEIGHT);
    // Skybox
    if (skybox) {
        skybox->Init();
        renderModules.push_back(skybox);
    }
    // Static SceneObjects
    for (auto& module : renderModules) {
        module->Init();
    }
    // Water Surface
    if (waterSurface) {
        waterSurface->Init();

        waterSurface->SetReflectionTexture(reflectionFBO_.GetColorTexture());
        waterSurface->SetRefractionTexture(refractionFBO_.GetColorTexture());
        waterSurface->SetRefractionDepthTexture(refractionFBO_.GetDepthTexture());
    }
    glEnable(GL_FRAMEBUFFER_SRGB);
    glEnable(GL_BLEND); // enable transparency
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void Renderer::Update(float dt) {
    if (waterSurface) {
        waterSurface->Update(dt);
    }
}

void Renderer::Render() {
    glEnable(GL_CLIP_DISTANCE0);
    glm::mat4 view = camera->GetViewMatrix();
    glm::mat4 projection = camera->GetProjectionMatrix(static_cast<float>(SCR_WIDTH) / SCR_HEIGHT);
    // TODO sigle-pass pipeline -> multi-pass pipeline
    if (skybox) {
        skybox->Render(view, projection);
    }

    for (auto& module : renderModules) {
        module->Render(view, projection);
    }

    if (waterSurface) {
        waterSurface->Render(view, projection);
    }
}

Camera& Renderer::GetCamera() const {
    return *camera;
}