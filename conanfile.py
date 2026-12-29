from conan import ConanFile
from conan.tools.cmake import CMakeDeps, CMakeToolchain, cmake_layout


class OmegaEngineRecipe(ConanFile):
    name = "omegaengine"
    settings = "os", "compiler", "build_type", "arch"
    # These Assimp formats are off because each one brings another library.
    default_options = {
        f"assimp/*:with_{name}": False
        for name in (
            "3mf_exporter", "blend", "gltf_exporter", "ifc",
            "m3d_exporter", "opengex", "pbrt_exporter",
        )
    }

    def requirements(self):
        self.requires("assimp/6.0.5")
        # Assimp asks for an older RapidJSON, but it also builds with this one.
        self.requires("rapidjson/cci.20250205", force=True)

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
