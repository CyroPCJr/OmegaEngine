from conan import ConanFile
from conan.tools.cmake import CMakeDeps, CMakeToolchain, cmake_layout


class OmegaEngineRecipe(ConanFile):
    name = "omegaengine"
    settings = "os", "compiler", "build_type", "arch"
    # ModelImporter reads .fbx, .obj and .dae. The formats below are off because each one
    # brings another library, and glTF also needs an older RapidJSON than ours.
    default_options = {
        f"assimp/*:with_{name}": False
        for name in (
            "3mf_exporter", "blend", "gltf", "gltf_exporter", "ifc",
            "m3d", "m3d_exporter", "opengex", "pbrt_exporter",
        )
    }

    def requirements(self):
        self.requires("assimp/6.0.5")
        self.requires("rapidjson/cci.20250205")

    def build_requirements(self):
        self.test_requires("gtest/1.18.0")

    def layout(self):
        # The same folders on every platform: build/Debug and build/Release.
        cmake_layout(self, generator="Ninja")

    def generate(self):
        CMakeDeps(self).generate()
        toolchain = CMakeToolchain(self, generator="Ninja")
        # The project has its own CMakePresets.json.
        toolchain.user_presets_path = False
        toolchain.generate()
