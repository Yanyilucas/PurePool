# PurePool - AI Coding Agent Instructions

## Project Overview

**PurePool** is an advanced OpenGL rendering engine for real-time water surface simulation with physically-based rendering (PBR). It demonstrates modern C++17 graphics programming with dynamic reflection/refraction effects, glTF model loading, and a modular rendering architecture.

**Tech Stack:** C++17 | OpenGL 4.1 | CMake | glTF/tinygltf | GLM | GLFW | Dear ImGui (via skybox rendering)

## Architecture

### Core Rendering Pipeline

```
App (main loop)
  └─ Renderer (owns scene hierarchy)
      ├─ Camera (view/projection matrices)
      ├─ Model (glTF loader, mesh pool, material/texture atlas)
      ├─ SceneObject[] (static geometry, uses IRenderable interface)
      ├─ WaterSurface (special SceneObject with reflection/refraction)
      ├─ Skybox (cubemap background, implements IRenderable)
      └─ Framebuffer[2] (reflection FBO, refraction FBO)
```

**Key Design Patterns:**
- **Component-based rendering:** `IRenderable` interface allows plugins (Skybox, WaterSurface, custom shaders)
- **Smart pointers:** `unique_ptr<Renderer>` in App, `shared_ptr<Model>` shared across render modules
- **Lazy initialization:** `Renderer::Init()` runs after GLFW window creation to access OpenGL context
- **Resource pooling:** `Model` loads glTF once, distributes textures/meshes to all consumers

### Water Surface Rendering (Key Innovation)

The `WaterSurface` class implements advanced water simulation:

1. **Clip-plane rendering:** Renderer renders scene twice (reflection/refraction) using `RenderWithClip()` to clip geometry above/below water plane
2. **Texture feedback:** Renderer sets `SetReflectionTexture()`, `SetRefractionTexture()`, `SetRefractionDepthTexture()` on WaterSurface
3. **Dynamic distortion:** DUDV map + time-based offset applies wave animations
4. **Fresnel effect:** Blends reflection/refraction based on view angle (via shader)

**WaterSurface initialization requires:**
- Water plane must be named with "water" prefix in glTF model (case-insensitive)
- Located at specific node index in `Model::GetModelNodes()`
- Uses dedicated shader: `water.vert` + `water.frag`

### glTF Model Loading

`Model` class wraps tinygltf library:
- **glTF files loaded from:** `../resources/blender/pools.glb` (relative to build/ dir)
- **Mesh extraction:** Each Primitive becomes a `Mesh` object with VAO/EBO
- **Material system:** Reads PBRMaterial from glTF extensions (baseColor, metallic, roughness, normal maps)
- **Node hierarchy:** Traverses glTF nodes to build `ModelNode` tree with local/global transforms
- **Camera extraction:** Reads embedded camera from glTF for initial view setup
- **Light sources (secondary):** Future support for light nodes embedded in glTF for precise light positions/properties

**Naming convention:** Mesh/node names filter gameplay logic—"water" prefix triggers WaterSurface instantiation.

### Resource Files

All runtime assets are located relative to build/ directory:

| Path | Content | Usage |
|------|---------|-------|
| `../resources/blender/pools.glb` | Scene geometry, materials, camera | Model loading via tinygltf |
| `../resources/hdr/*.{exr,hdr}` | High dynamic range images | IBL environment texture (planned) |
| `../resources/skybox/*.jpg` | Cubemap faces (future refactor) | Skybox background rendering |
| `../resources/water/normalMap.*` | Water surface normal perturbation | WaterSurface wave detail |
| `../resources/water/dudvMap.*` | Dynamic DUDV distortion texture | WaterSurface wave animation |

## Development Workflow

### Build & Run

```bash
cd /Users/lz/Desktop/PurePool
mkdir -p build && cd build
cmake ..
make -j$(nproc)
./PurePool
```

**Platform-specific notes:**
- **macOS:** Requires Cocoa/IOKit/CoreFoundation frameworks (auto-linked in CMakeLists.txt)
- **Linux:** Requires X11, pthread, dl linkage
- **Windows:** Links opengl32 directly

### Adding New Features

**New Renderable Component:**
1. Create header in `code/Inc/your_component.h` extending `IRenderable`
2. Implement `Init()`, `Update(dt)`, `Render(camera, aspect)`, `RenderWithClip()`
3. Create shader pair: `code/Shaders/your_component.{vert,frag}`
4. Register in `Renderer::Renderer()` constructor by instantiating and pushing to `renderModules`

**New Shader:**
- **Vertex attributes:** Location 0=position, 1=normal, 2=texCoord, 3=tangent, 4=bitangent (see `water.vert`)
- **Uniforms:** Pass `model`, `view`, `projection`, `clipPlane` (for refraction clipping)
- **Clip plane math:** `gl_Position = projection * view * model * vec4(pos, 1); if(dot(clipPlane, worldPos) < 0) gl_Position.w = -1;` (see `water.vert`)

### Resource Management

**Shader loading:**
```cpp
Shader shader("path/to/vertex.vert", "path/to/fragment.frag");
// Paths are relative to executable run directory (build/)
```

**Texture loading:**
- Use `Texture2D(path)` for per-object textures
- glTF textures auto-loaded via `Model::textures` vector

**Framebuffer usage:**
```cpp
reflectionFBO.Init(width, height);
reflectionFBO.Bind();
// render to FBO
Framebuffer::Unbind(); // restore default framebuffer
GLuint colorTex = reflectionFBO.GetColorTexture();
```

## Code Organization

| Directory | Purpose |
|-----------|---------|
| `code/Inc/` | Header files (interfaces, declarations) |
| `code/Src/` | Implementation files |
| `code/Shaders/` | GLSL vertex/fragment shaders |
| `external/` | Third-party submodules (glfw, glad, glm, stb, tinygltf) |
| `resources/` | Runtime assets (glTF models, skybox cubemaps, HDR, textures) |
| `build/` | CMake output (do not commit) |

## Important Implementation Details

### Camera System

- **Constructor:** Takes `CamInfos` struct with defaults (FOV=45°, YAW=-90°, PITCH=0°)
- **Reflected camera:** `Camera::MakeReflectedCamera(waterHeight)` flips Y for water reflections
- **Perspective fix:** Call `GetProjectionMatrix(aspect)` each frame to handle window resizing

### PBR Material Structure

Materials contain:
- **Texture references:** `PBRTextureInfo` stores index into `Model::textures` array + UV channel
- **Factors:** `baseColorFactor`, `metallicFactor`, `roughnessFactor` (blended with textures in shader)
- **Alpha modes:** OPAQUE (solid), MASK (binary), BLEND (translucent with `alphaCutoff`)

### Vertex Attributes

Vertex attributes (layout 0-4) apply only to **glTF-loaded meshes** (SceneObject, WaterSurface):
- Location 0: Position (vec3)
- Location 1: Normal (vec3)
- Location 2: TexCoord (vec2)
- Location 3: Tangent (vec3)
- Location 4: Bitangent (vec3)

**Note:** Custom geometries or procedural meshes may define different layouts as needed.

### Frame Timing

```cpp
// In App::run()
deltaTime = currentFrame - lastFrame;
renderer->Update(deltaTime);
renderer->Render();
```

Water animation and camera movement use `deltaTime` for framerate-independent motion.

## Common Debugging Patterns

- **Black screen:** Check FBO attachment status or shader compilation errors (printed to stdout)
- **Flickering water:** Verify clip planes computed correctly in `WaterSurface::ComputeClipPlanes()`
- **Missing textures:** Ensure glTF path `../resources/blender/pools.glb` exists relative to build dir
- **Camera stuck:** Check `glfwGetInputMode()` for mouse input focus in GLFW callbacks

## Git Conventions

- **Branch naming:** Feature branches use task prefix (e.g., `LightingSystem`)
- **Shader changes:** Both `.vert` and `.frag` files must be committed together
- **CMake changes:** Update minimum version comment if adding new C++ features

## Future Extension Points

- **Post-processing:** Add new Framebuffer-based effects in Renderer
- **Lighting (In Progress - LightingSystem branch):**
  - **Primary goal:** IBL (Image-Based Lighting) from Skybox via precomputed irradiance/BRDF LUTs
  - **Secondary goal:** Load precise light sources from glTF nodes for direct lighting
  - **Motivation:** Enable more realistic water surface and PBR material rendering
- **Physics:** Water simulation could accept runtime Mesh deformation (currently static)
- **Instancing:** Batch repeated objects via OpenGL instancing in Mesh::Draw()
