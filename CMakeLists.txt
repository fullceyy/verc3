cmake_minimum_required(VERSION 3.30)
project(verce LANGUAGES C CXX)

# Same folder build output guard;
if(PROJECT_SOURCE_DIR STREQUAL PROJECT_BINARY_DIR) # if last project() -S is == as -B project() then;
    message(FATAL_ERROR "In-source build prevention. Use cmake -B build")
endif()

# Build type default to DEBUG;
get_property(_multi GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)

if(NOT _multi AND NOT CMAKE_BUILD_TYPE) # if not multi config generator, and no build type spec;
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE) # default to DEBUG
endif()

# Global language settings;
set(CMAKE_CXX_STANDARD 23) # CPP 23;
set(CMAKE_CXX_STANDARD_REQUIRED ON) # 23 is now mandatory;
set(CMAKE_CXX_EXTENSIONS OFF) # rely on std, no gnu;
set(CMAKE_CXX_SCAN_FOR_MODULES OFF) # I don't use modules, no need for cmake to scan them;

set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # compile commands for LSP;

set(OpenGL_GL_PREFERENCE GLVND)
find_package(OpenGL REQUIRED) # root, so Opengl is visible;

set(CMAKE_DEBUG_POSTFIX "d" CACHE STRING "" FORCE)

add_subdirectory(tplibs)
add_subdirectory(src)
