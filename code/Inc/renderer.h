#pragma once
#include<vector>
#include<memory>
#include"camera.h"
#include"model.h"
#include"framebuffer.h"
#include"skybox.h"
#include "water_surface.h"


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
    std::shared_ptr<Skybox> skybox;
    std::shared_ptr<WaterSurface> waterSurface;

    ReflectionFBO reflectionFBO_;
    RefractionFBO refractionFBO_;
};