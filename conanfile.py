import os

from conan import ConanFile
from conan.tools.cmake import CMakeDeps, CMakeToolchain, cmake_layout


class OmegaEngineRecipe(ConanFile):
    name = "omegaengine"
    settings = "os", "compiler", "build_type", "arch"
    # Turned off because each one brings other libraries. The sound comes from miniaudio, which
    # uses the libraries of the system without building them. Without Wayland, SDL uses
    # XWayland on the Linux desktops that no longer have X11.
    default_options = {
        "assimp/*:with_3mf_exporter": False,
        "assimp/*:with_blend": False,
        "assimp/*:with_gltf_exporter": False,
        "assimp/*:with_ifc": False,
        "assimp/*:with_m3d_exporter": False,
        "assimp/*:with_opengex": False,
        "assimp/*:with_pbrt_exporter": False,
        "sdl/*:audio": False,
        "sdl/*:camera": False,
        "sdl/*:dbus": False,
        "sdl/*:opengl": False,
        "sdl/*:tray": False,
        "sdl/*:wayland": False,
    }

    def requirements(self):
        self.requires("assimp/6.0.5")
        # Assimp asks for an older RapidJSON, but it also builds with this one.
        self.requires("rapidjson/cci.20250205", force=True)
        self.requires("sdl/3.4.16")
        self.requires("imgui/1.93.1-docking")
        self.requires("miniaudio/0.11.26")
        self.requires("meshoptimizer/1.3")
        self.requires("stb/cci.20230920")  # the version that Assimp uses

    def build_requirements(self):
        self.test_requires("gtest/1.18.0")
        # They convert the HLSL shaders to Vulkan and Metal.
        self.tool_requires("glslang/1.4.357.0", options={"enable_optimizer": False})
        self.tool_requires("spirv-cross/1.4.357.0")

    def layout(self):
        # The same folders on every platform: build/Debug and build/Release.
        cmake_layout(self, generator="Ninja")

    def generate(self):
        CMakeDeps(self).generate()
        toolchain = CMakeToolchain(self, generator="Ninja")
        # The project has its own CMakePresets.json.
        toolchain.user_presets_path = False
        backends = os.path.join(self.dependencies["imgui"].package_folder, "res", "bindings")
        toolchain.variables["IMGUI_BACKENDS_DIR"] = backends.replace("\\", "/")
        toolchain.generate()
