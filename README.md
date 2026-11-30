# ML Game Engine

![deferred rendering no lighitng](ProjectAssets/deferred_renderer_nolighting.png)

This is a game engine built in C++ with CUDA and LibTorch support
designed to provide a sandbox for ML-first techniques.

It is also designed to test different rendering techniques with a simple render API that is easy to extend.

# design philosophy

All aspects of the engine are instanced and use factories with simple APIs for developers to use without worrying about memory management or organization.

Core aspects of the engine (e.g., the game loop, render engine, game objects, shaders, etc.) utilize OOP inheritance to make swapping between different objects and structures (such as switching the scene graph datastructure) is as simple as changing the type in a factory.

The engine is also designed to provide a test bed for training and deploying machine learning techniques by integrating LibTorch directly into the engine so all data is potentially available to ML models as inputs or GT outputs.

# Why this exists

This engine was created from frustration while working with Unreal Engine 5, specifically when implementing computer vision features in virtual production workflows.

# Roadmap:

The plan is to use this engine to test real-time rendering algorithms. \
On the list so far:
- [ ] Radiance Cascades
- [ ] ReSTIR Hardware RT
- [ ] Neural techniques for assisting path tracing
- [ ] Voronoi cell volume tracing following [VoroTracing](https://github.com/zenseact/VoroTracing) and [Radiant Foam](https://radfoam.github.io/)

# Voronoi cell traversal for rendering volumes

This has two components:
1. representing complex heterogeneous volumes without voxelizing the scene
2. sub-surface scattering in meshes

# Building with CMake

> The following was tested on Ubuntu.

The CMake target builds the C++ application and copies its assets and shaders
next to the executable. Configure and build it with:

```sh
cmake -S . -B build
cmake --build build --config Debug
```

The required external dependencies are:

- SDL3
- OpenGL
- GLEW
- GLM
- spdlog
- stb_image (header only)
- Python 3 development files (headers and library, for the Python C API)
