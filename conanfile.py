from conan import ConanFile
from conan.tools.cmake import cmake_layout

class SLAppConan(ConanFile):
    name = "slapp"
    version = "0.1.0"
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps", "CMakeToolchain"
    license = "GPL-3.0-or-later"

    def requirements(self):
        self.requires("gsl/2.7.1")
        self.requires("slcompute/0.0.2")

    def layout(self):
        cmake_layout(self)
