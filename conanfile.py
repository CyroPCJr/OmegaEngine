from conan import ConanFile
from conan.tools.cmake import CMakeDeps, CMakeToolchain, cmake_layout


class OmegaEngineRecipe(ConanFile):
    name = "omegaengine"
    settings = "os", "compiler", "build_type", "arch"

    def requirements(self):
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
