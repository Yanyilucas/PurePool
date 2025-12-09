# PurePool

[![C++17](https://img.shields.io/badge/C++-17-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B17) [![OpenGL](https://img.shields.io/badge/OpenGL-4.1-green.svg)](https://www.opengl.org/) [![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)

> **一个现代OpenGL水面渲染toy project，展示实时反射/折射和PBR材质系统** 🌊

![image-20251209155953476](./README.assets/image-20251209155953476.png)

动态效果展示:

![purepool](./README.assets/purepool.gif)

## ✨ 核心亮点

### 🌊 **真实水面效果**

- **实时反射/折射渲染** - 使用FBO双重渲染实现动态水镜效果
- **动态扰动效果** - DUDV贴图 + Normal Map驱动的真实水面扰动  
- **菲涅尔混合** - 基于视角的反射/折射自然过渡

### 🎨 **现代渲染管线**
- **PBR材质系统** - 金属度/粗糙度工作流
- **glTF 2.0支持** - 基于 [tinygltf](https://github.com/syoyo/tinygltf) 完整的3D资产加载
- **模块化架构** - 基于接口的可扩展设计
- **跨平台兼容** - macOS/Windows/Linux

## 🚀 快速开始

```bash
# 克隆项目
git clone --recurse-submodules https://github.com/Yanyilucas/PurePool.git
cd PurePool

# 构建项目
mkdir build && cd build
cmake ..
make

# 运行
./PurePool
```

## 🛠️ 技术栈

| 组件 | 版本 | 用途 |
|------|------|------|
| **C++** | 17+ | 核心语言 |
| **OpenGL** | 4.1+ | 图形渲染API |
| **CMake** | 3.10+ | 构建系统 |
| **GLFW** | 3.3+ | 窗口管理 |
| **GLM** | - | 数学库 |
| **tinygltf** | - | 3D模型加载 |
| **stb_image** | - | 纹理加载 |

## 📂 项目架构

```
PurePool/
├── code/                    # 源代码
│   ├── Inc/                # 头文件
│   ├── Src/                # 实现文件
│   └── Shaders/            # GLSL着色器
├── resources/              # 资源文件
│   ├── blender/           # 3D模型
│   ├── water/             # 水面贴图
│   └── skybox/            # 天空盒
└── external/              # 第三方库
```

## 🚧  未来计划

- [ ] 阴影系统: 加入 Shadow Mapping Pass
- [ ] 完整水面反射: WaterSurface 支持天空与场景反射
- [ ] 后处理: 可拓展的 PostProcess 框架
- [ ] 高级水体效果
- [ ] 实验性光追模块

## 💡 项目贡献

这是一个学习型toy project，欢迎：
- 🐛 报告Bug或问题
- 💡 提出功能建议  
- 🔧 提交代码改进

## 📄 开源协议

MIT License - 自由使用，无需署名

---

_这个项目展示了现代OpenGL编程的核心概念，适合图形学学习和实验 🎓_