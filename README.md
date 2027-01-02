# Omega Engine

[![License](http://img.shields.io/:license-mit-blue.svg?style=flat-square)](http://badges.mit-license.org)

# Table of Contents
1. [About](#about)
2. [How to use](#how-to-use)
3. [Features](#features)
4. [External Libraries](#external-libraries)
5. [License](#license)
6. [Acknowledgments](#acknowledgments)

## About
Omega engine is a Custom Game Engine developed using C++23. It draws with SDL GPU and runs on macOS, Linux and Windows. 

The purpose to build this project to understand better how engines works under the hood to develop games.

---

## How to use it

The engine builds with CMake, Ninja and Conan on macOS, Linux and Windows. The build covers `Core`, `Math`, `Input`, `Audio`, `Physics`, `AI`, `Graphics`, `OmegaEngine`, the `ModelImporter` tool, the examples of `VGP242`, `VGP330`, `VGP332` and `VGP334`, `CpuBenchmark`, `GpuProof`, `HelloAudio`, `HelloAudio3D`, `RenderBenchmark`, `TestGame` and the unit tests. All of it draws with SDL GPU.

The last version for Visual Studio and Direct3D 11 is on commit `4709ea1`.

### Prerequisites

* A C++23 compiler: Apple Clang (Xcode 26), GCC 15 or Visual Studio 2026
* CMake 3.25 or newer, Ninja and Conan 2

On macOS:

```sh
xcode-select --install
brew install cmake ninja conan
conan profile detect
```

### Build and test

```sh
conan install . -s build_type=Debug -s compiler.cppstd=23 --build=missing
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

For a release build, use `build_type=Release` and the `release` preset.

On Linux, SDL also needs the X11 and udev development packages. To let Conan install them, add `-c tools.system.package_manager:mode=install -c tools.system.package_manager:sudo=True` to `conan install`.

On Windows, run `build\Debug\generators\conanbuild.bat` in the same Command Prompt before the CMake commands, so that Ninja can find the compiler.

### Run an example

```sh
bin/Debug/01_HelloWindow
```

It opens a black window. Close it or press Esc to quit.

`bin/Debug/GpuProof` draws a triangle, a textured cube, an animated model, a sprite and a text with [SDL GPU](https://wiki.libsdl.org/SDL3/CategoryGPU), the graphics API of the engine. It uses Metal on macOS, Vulkan on Linux, and Direct3D 12 or Vulkan on Windows. The FPS counter in the top left corner is `DebugUI::ShowFps`, which any program that uses `DebugUI` can call.

`bin/Debug/HelloAudio` has buttons to play sounds and music, and to change the volumes. `bin/Debug/HelloAudio3D` has a car that goes around the camera and a coin in a fixed place. Use headphones to hear where each one is.

`bin/Release/RenderBenchmark` draws 100 animated characters with and without the shadows of each type of light, writes the time of each case to the log, and closes. Use the release build, because Debug is much slower.

`bin/Release/CpuBenchmark` writes to the log how long the CPU takes to read models, animate characters and move boxes, with one thread and with one for each core. It does not open a window.

Each example also runs for a few frames as a test, with the variable `OMEGA_EXIT_AFTER_FRAMES`. The examples are in `Examples`. To build only the engine, configure with `-DOMEGA_BUILD_EXAMPLES=OFF`.

### Threads

`ParallelFor`, in `Framework/Core/Inc/JobSystem.h`, shares the items of a loop between the threads of the `JobSystem`, and returns when all of them are done. The application starts the system. To debug with only one thread, set `AppConfig::threadCount` to 1.

The body of the loop can only change the data of its own items. Creating and destroying game objects, the GPU, the window, the input, Dear ImGui and `SimpleDraw` belong to the main thread.

On macOS and Linux, configure with `-DOMEGA_THREAD_SANITIZER=ON` to find two threads that use the same memory at the same time.

### Shaders

The shaders are written in HLSL, in `Assets/Shaders`. The build converts them to SPIR-V, MSL and, on Windows, DXBC, and writes the results to `bin/<Config>/Shaders`. `omega_add_shaders`, in `cmake/OmegaShaders.cmake`, does this for the files listed in `Framework/Graphics/CMakeLists.txt`. SDL accepts at most 4 constant buffers of 4 KB in each stage. A larger one is declared as a `StructuredBuffer`, as in `Standard.fx`, and C++ still uses `ConstantBuffer`.

### Convert a model

`ModelImporter` converts formats such as `.fbx`, `.obj`, `.dae` and `.gltf` to the format of the engine:

```sh
bin/Debug/ModelImporter Assets/Models/Capoeira/Capoeira.fbx Capoeira.model
```

It writes the `.model`, `.materialData`, `.skeleton` and `.animset` files, and the embedded textures, to the folder of the output file.

### VS Code

Open the folder and install the recommended extensions. Run the task `Conan: install (Debug)` once, then select the `Debug` preset in CMake Tools. To debug, choose a launch target in CMake Tools and press F5.

---

## Features

#### Artificial intelligence
* Implemented Agents, AIWorld and Entities, with that AIWorld can manage Agents along the world.
* Implemented `Finite-State-Machine` supporting Agents that can switching states behaviours along the AIWorld.
* Implmented pathfinding algorithms such as `Breadth-first search`, `Depth-first search`, `Dijkstra` and `A-star` allow for Agents moving along the graph.
* Implemented Steering behaviors module so that can help agents to move more natural and smoothly. Support behavios such as:
  * Alignment Group
  * Cohesion Group
  * Separation Group
  * Evade
  * Flee
  * Arrive
  * Seek
  * Wandering
  * Avoidance Obstacle
  * Hide

#### Audio
* Implemented `AudioSystem` to play sound effects and music from `.wav`, `.ogg`, `.mp3` and `.flac` files. `App` starts it, and it also works on computers without a sound device.
  * Sound effects: `LoadSound` and `Play`, with volume, pitch, pan and loop for each one.
  * Music: `PlayMusic` reads the file while it plays, and `fadeTime` makes a smooth change from one music to the next.
  * Separate volumes for everything, the sound effects and the music.
  * Sounds in 3D: `Play3D`, `SetPosition` and `SetListener`. The side, the volume and the pitch (Doppler effect) follow the position and the speed. A sound in a loop that is out of reach costs almost nothing.
  * In a `GameWorld`, `AudioSourceComponent` plays a sound where its object is, and `AudioService` hears it from the active camera.

#### Core
* Implemented window initialization using SDL.
* Implemented Memory management:
  * `Block Allocator`: Store and release a certain chunk of memory of objects avoiding memory fragmentation. 
  * `Typed Allocator`: Custom Class types that can used whitin block allocator.
  * `Handle`: Handle Pool that manages accessibility and checks the validation of Handles.
* Implemented the `LOG` macro, which works in Debug and Release. `OpenLogFile`, or `logFile` in `AppConfig`, also writes the log to a file.
* Implemented Meta System witch is usefull to retrieve objects information in run time: Including support : `ARRAY`, `POINTER`, `CLASS`, `FIELD`

#### Graphics
* Animation: 
  * Implemented support to save and load animation keyframe using Assimp API once is extract model.
  * Implemented play animation once the file is loaded.
  * Implemented smooth transitions between the animations of a model with `Animator::PlayAnimation(index, blendTime)`. `ModelLoader::AddAnimations` takes them from other files of the same character.
  * Implemented support to draw Skeletal using `SimpleDraw` with Debug UI (Dear ImGui).
  * Implemented Camera witch allow to move around and oriented into the world view.
  * Implemented directional, point and spot lights in `Standard.fx`. The point and spot ones go in `LocalLights`, in the constant buffer 6 of the pixel shader.
  * Implemented `ShadowCamera` to draw the depth map of a directional light around what the camera sees.
  * Implemented shadows of the point and spot lights. Set `castShadow` in `PointLightComponent` or `SpotLightComponent`. Each world has up to 16 depth maps, of `ShadowSettings::localMapSize` pixels, for the lights closest to the camera: a spot light uses one, and a point light uses up to 6.
  * Material: Support `Textures`, `Colors`,`LightTypes`, `Material` and `Sampler`.
  * Implemented `Camera::GetFrustum` and `Model::IsVisible` to skip the models that the camera does not see.
* Mesh:
  * Implemented `MeshBuilder` withc allowed to rendere differents shapres such as: `Cube`,`Plane`, `Sphere`, `Quads` and `Cylinder`.
  * Implemented `VertexTypes` to cache information from `MeshBuilder`.
  * Implemented `SimpleDraw` using for visual debuging.
* Renderer:
  * Implemented `TexturesManager` to load, assign and render the textures using SDL GPU as render pipeline.
  * Implemente `SpriteRendererManager` support to draw fonts and load 2D textures with position and scale.

#### Math
* Linear Algebra: Vector2, Vector3, Vector4, Matrix3, Matrix4, Quaternion and Perlin Noise.
* Geometry: AABB, OBB, Ray, Sphere, Circle, Line Segment, Rectangle, Plane and Frustum.
* Collision tests in 3D: `Intersect` for a ray, a sphere, an AABB or an OBB against a sphere, an AABB or an OBB.
* Implemented `EngineMath` as helper class to support all functionality such geometry intersections and helper function for linear algebra.

#### Physics
* Implmented Physics World to manage all physics particles and constraints in the scene.
* Implemented Particles system using Verlet integration.
* Constratints can be applied either fixed or spring constraints.

---

## External Libraries

* [Assimp](https://github.com/assimp/assimp) used to import 3D models
* [Dear ImGui](https://github.com/ocornut/imgui) used for Debug UI
* [miniaudio](https://github.com/mackron/miniaudio) used to play sounds
* [RapidJson](https://github.com/Tencent/rapidjson/) used to serialize and deserilize Json files
* [SDL](https://github.com/libsdl-org/SDL) used for the window, input and graphics
* [stb](https://github.com/nothings/stb) used to load images, render fonts and read `.ogg` files

Conan downloads them. The versions are in `conanfile.py`.

---

## License

- Copyright(c) 2021 CyroPCJr <a href="https://github.com/CyroPCJr/OmegaEngine/blob/main/LICENSE" target="_blank">LICENSE.md</a>.

---

## Acknowledgments
* Peter Chan
