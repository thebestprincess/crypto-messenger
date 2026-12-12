import os
from conan import ConanFile
from conan.tools.cmake import CMakeDeps, CMakeToolchain, cmake_layout


class MessengerRecipe(ConanFile):
    name = "messenger"
    version = "0.1.0"
    settings = "os", "compiler", "build_type", "arch"

    options = {
        "with_server": [True, False],
        "with_client": [True, False],
        "with_tests": [True, False],
    }
    default_options = {
        "with_server": True,
        "with_client": True,
        "with_tests": True,
        "spdlog/*:header_only": False,  # speeds up recompilation
        "libpq/*:shared": True,
        "boost/*:header_only": True
    }

    def layout(self):
        cmake_layout(self)

    def requirements(self):
        self.requires("grpc/1.84.0")
        self.requires("spdlog/1.17.0")
        self.requires("openssl/3.6.5")
        self.requires("libsodium/1.0.22")
        self.requires("magic_enum/0.10.0")
        self.requires("jwt-cpp/0.7.2")
        self.requires("nlohmann_json/3.12.0")
        self.requires("boost/1.91.0")

        if self.options.with_server:
            self.requires("libpqxx/8.0.2")
            self.requires("redis-plus-plus/1.3.15")
            self.requires("rabbitmq-c/0.17.0")

        if self.options.with_client:
            self.requires("sqlitecpp/3.4.0")

    def build_requirements(self):
        if self.options.with_tests:
            self.test_requires("gtest/1.18.0")

    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()

        tc = CMakeToolchain(self)
        tc.user_presets_path = "ConanPresets.json" # create a file instead of overwriting

        protobuf_dir = self.dependencies["protobuf"].package_folder
        ext = ""
        protoc_path = os.path.join(protobuf_dir, "bin", f"protoc{ext}").replace("\\", "/")
        tc.variables["PROTOC_PROGRAM"] = protoc_path

        tc.generate()
