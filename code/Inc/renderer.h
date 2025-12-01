#pragma once
#include<vector>
#include<memory>
#include"camera.h"
#include"model.h"
#include"irenderable.h"
#include"framebuffer.h"


class Renderer {
public:
    Renderer(int width, int height);
    ~Renderer() = default;

    void Init();
    void Update(float dt);
    void Render();
    Camera& GetCamera() const;

    int SCR_WIDTH;
    int SCR_HEIGHT;
private:
    std::unique_ptr<Camera> camera;
    std::shared_ptr<Model> model;
    
    
    std::vector<std::shared_ptr<IRenderable>> renderModules;
    std::vector<std::shared_ptr<IRenderable>> transparentModules;

    ReflectionFBO reflectionFBO_;
    RefractionFBO refractionFBO_;
};